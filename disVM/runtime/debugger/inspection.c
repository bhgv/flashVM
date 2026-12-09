/* Copyright (c) 2026 bhgv
 * EN: Bounded rooted stack/MP/object reads, under a frozen source and shared guards.
 * RU: Bounded rooted stack/MP/object чтение, при frozen source и shared guards.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "pool.h"
#include "heap_pool.h"
#include "managed_owner.h"
#include "internal.h"
#include "migration_source.h"
#include "frames.h"
#include "census.h"
#include "symbols.h"
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern Pool *heapmem; /* Source root lifetime is pinned by acknowledged debug gate. */


/* EN: Copy the frame's location and resolve its original logical instruction.
 * RU: Скопировать позицию кадра и определить исходную логическую инструкцию. */
static int frame_location(const DebugTarget *target, const DebugFrame *frame, unsigned index,
                          DVM_DiagnosticLocation *location)
{
    dvm_diagnostic_location_copy(location, frame->module, frame->pc);
    return (location->flags & DVM_LOCATION_VALID) ?
        location->next_pc - (index != 0 || !target->boundary) : -1;
}


/* [GC:] EN: Publish metadata for this frozen frame, with in-memory script
 * symbols if available. A caller/idle frame stores a return address.
 * RU: Скопировать метаданные остановленного кадра и доступные символы скрипта.
 * Сохранённый кадр вызова или ожидания содержит адрес возврата. */
static void trace_frame(const DebugTarget *target, const DebugFrame *frame, unsigned index,
                        char *output, size_t capacity)
{
    DVM_DiagnosticLocation location;
    char namehex[DVM_DIAG_NAME_BYTES * 2 + 1];
    char pathhex[DVM_DIAG_PATH_BYTES * 2 + 1];
    char symbols[DVM_SCRIPT_SYMBOL_VIEW] = "";
    char span[64];
    int pc = frame_location(target, frame, index, &location);
    dvm_script_symbol_hex(namehex, sizeof(namehex), location.name);
    if (namehex[0] == '-')
    {
        namehex[0] = 0;
    }
    dvm_script_symbol_hex(pathhex, sizeof(pathhex),
        location.flags & DVM_LOCATION_PATH_TRUNCATED ? NULL : location.path);
    dvm_script_symbols_view(dvm_debug_module_symbols(frame->module->m), location.name, pc, location.nprog, symbols);
    dvm_script_symbols_span(dvm_debug_module_symbols(frame->module->m), location.name, pc, location.nprog, span);
    int used = snprintf(output, capacity,
        "{\"ok\":true,\"frame\":%u,\"pc\":%d,\"instructions\":%d,\"bytes\":%d,\"flags\":%d,"
        "\"namehex\":\"%s\",\"pathhex\":\"%s\",\"sourcepc\":%d,\"steps\":%lu,\"span\":\"%s\"",
        index, location.next_pc, location.nprog, frame->type->size, location.flags, namehex, pathhex,
        pc, target->steps, span);
    if (used < 0 || (size_t)used + 3 >= capacity)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"frame output limit\"}\n");
        return;
    }
    if (symbols[0] && (size_t)used + strlen(symbols) + 16 < capacity)
    {
        used += snprintf(output + used, capacity - used, ",\"symbols\":\"%s\"", symbols);
    }
    memcpy(output + used, "}\n", 3);
}


/* [GC:] EN: Find a rooted stack/MP region and immutable map. The returned base
 * never leaves this ACTIVE inspector call; no pointer supplied by client is used.
 * RU: Найти rooted stack/MP region и immutable map. Base не выходит из ACTIVE
 * inspector call; client не передаёт pointer для разыменования. */
static int region(const DebugFrame *frame, const char *name, uchar **base, size_t *size, Type **type)
{
    if (!strcmp(name, "stack"))
    {
        *base = frame->data;
        *type = frame->type;
        *size = (size_t)frame->type->size;
        return 1;
    }
    if (!strcmp(name, "mp") && frame->module->MP && frame->module->MP != H)
    {
        ulong capacity;
        *base = frame->module->MP;
        *type = D2H(*base)->t;
        capacity = poolmsize(heapmem, D2H(*base));
        if (capacity < sizeof(Heap) || !*type || *type == H)
        {
            return 0;
        }
        *size = capacity - sizeof(Heap);
        return 1;
    }
    return 0;
}


/* [GC:] EN: Copy up to64 bytes from a named rooted region or one mapped strong
 * reference within it. Guards pin the incoming reference and copied byte span;
 * no retain/mark/destructor, arbitrary native address or getter is involved.
 * RU: Копировать до64 bytes named rooted region либо одного mapped strong
 * reference внутри него. Guards удерживают incoming reference и byte span;
 * без retain/mark/destructor, arbitrary native address либо getter. */
static int read_bytes(const DebugFrame *frame,
                      const char *name,
                      int object,
                      unsigned long long slot,
                      unsigned long long offset,
                      unsigned int count,
                      unsigned char *output,
                      size_t *extent,
                      int *kind)
{
    uchar *base;
    Type *type;
    size_t size;
    DVM_RangeAccess access = {0};
    DVM_CellResult claim;
    if (!count || count > 64 || !region(frame, name, &base, &size, &type))
    {
        return 0;
    }
    if (object)
    {
        void *value;
        ulong capacity;
        size_t field;
        if (slot > size || sizeof(value) > size - (size_t)slot || slot % sizeof(value))
        {
            return 0;
        }
        field = (size_t)slot / sizeof(value);
        if ((field / 8) >= (size_t)type->np || !(type->map[field / 8] & (0x80U >> (field % 8))))
        {
            return 0;
        }
        claim = dvm_managed_ranges_begin(base + (size_t)slot, sizeof(value), NULL, 0, &access);
        if (claim != DVM_CELL_ACQUIRED)
        {
            return claim == DVM_CELL_BUSY ? -1 : 0;
        }
        memcpy(&value, base + (size_t)slot, sizeof(value));
        if (!value || value == H)
        {
            dvm_range_access_end(&access);
            return 0;
        }
        capacity = poolmsize(heapmem, D2H(value));
        if (capacity < sizeof(Heap))
        {
            dvm_range_access_end(&access);
            return 0;
        }
        *kind = D2H(value)->t == &Tarray ? 1 : D2H(value)->t == &Tstring ? 2 : 3;
        base = value;
        size = capacity - sizeof(Heap);
        if (offset > size || count > size - (size_t)offset)
        {
            dvm_range_access_end(&access);
            return 0;
        }
        claim = dvm_range_access_extend(&access, base + (size_t)offset, count);
    }
    else
    {
        if (offset > size || count > size - (size_t)offset)
        {
            return 0;
        }
        claim = dvm_managed_ranges_begin(base + (size_t)offset, count, NULL, 0, &access);
    }
    if (claim == DVM_CELL_ACQUIRED)
    {
        memcpy(output, base + (size_t)offset, count);
        *extent = size;
    }
    if (access.domain)
    {
        dvm_range_access_end(&access);
    }
    return claim == DVM_CELL_ACQUIRED ? 1 : claim == DVM_CELL_BUSY ? -1 : 0;
}


/* [GC:] EN: Copy a bounded set of aligned frame data words. Represent mapped
 * pointers by their presence, keeping native addresses out of the result.
 * RU: Скопировать ограниченное число слов кадра. Для указателей вывести
 * наличие ссылки, не передавая адреса. */
static void locals(const DebugFrame *frame, unsigned long steps, char *output, size_t capacity)
{
    char text[512];
    size_t used = 0;
    unsigned emitted = 0;
    for (size_t offset = NREG * IBY2WD; offset + sizeof(WORD) <= (size_t)frame->type->size &&
            emitted < 12; offset += sizeof(WORD))
    {
        size_t slot = offset / sizeof(void *);
        int pointer = slot / 8 < (size_t)frame->type->np &&
            (frame->type->map[slot / 8] & (0x80U >> (slot % 8)));
        DVM_RangeAccess access = {0};
        if (dvm_managed_ranges_begin(frame->data + offset, sizeof(WORD), NULL, 0, &access) != DVM_CELL_ACQUIRED)
        {
            break;
        }
        WORD word;
        memcpy(&word, frame->data + offset, sizeof(word));
        dvm_range_access_end(&access);
        int count;
        if (pointer)
        {
            count = snprintf(text + used, sizeof(text) - used, "+%lu:%s ", (unsigned long)offset,
                word && (uintptr)word != (uintptr)H ? "ref" : "nil");
        }
        else
        {
            count = snprintf(text + used, sizeof(text) - used, "+%lu:0x%llx ", (unsigned long)offset,
                (unsigned long long)(uintptr)word);
        }
        if (count < 0 || (size_t)count >= sizeof(text) - used)
        {
            break;
        }
        used += (size_t)count;
        ++emitted;
    }
    text[used] = 0;
    snprintf(output, capacity, "{\"ok\":true,\"locals\":\"%s\",\"steps\":%lu}\n", text, steps);
}


/* EN: Report whether the retained stop permits edits independently of the selected frame.
 * RU: Указать, допускает ли удерживаемая остановка правки, независимо от кадра. */
static int writable_stop(const DebugTarget *target)
{
    return !target->fault && !target->closing && !target->terminate &&
        !target->migration_requested && !target->migration_sealed;
}


/* [GC:] EN: Admit one scalar edit at the still-retained stop and exact stack frame.
 * RU: Принять правку скаляра для всё ещё удерживаемой остановки и точного кадра. */
static void edit_watch(DebugTarget *target, const char *arguments, char *output, size_t capacity)
{
    char ordinal[4], stop[21], path[729], previous[63], desired[97], extra;
    if (sscanf(arguments, " %3[0-9] %20[0-9] %728[0-9a-f/] %62[0-9a-f] %96[0-9a-f] %c",
               ordinal, stop, path, previous, desired, &extra) != 5)
    {
        return;
    }
    errno = 0;
    unsigned long steps = strtoul(stop, NULL, 10);
    if (errno || steps != target->steps || !writable_stop(target))
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"stale or read-only stop\"}\n");
        return;
    }
    unsigned index = (unsigned)strtoul(ordinal, NULL, 10);
    DebugFrame frame;
    if (dvm_debug_frame(target, index, &frame))
    {
        DVM_DiagnosticLocation location;
        int pc = frame_location(target, &frame, index, &location);
        dvm_debug_watch_edit(&frame, pc, path, previous, desired, output, capacity);
    }
}


/* [GC:] EN: Copy an array range only at the advertised retained step and frame ordinal.
 * RU: Читать диапазон массива только на указанной удерживаемой остановке и в указанном кадре. */
static void page_watch(DebugTarget *target, const char *arguments, char *output, size_t capacity)
{
    char ordinal[4], stop[21], start[11], path[729], extra;
    if (sscanf(arguments, " %3[0-9] %20[0-9] %10[0-9] %728[0-9a-f/] %c",
               ordinal, stop, start, path, &extra) != 4)
    {
        return;
    }
    errno = 0;
    unsigned long steps = strtoul(stop, NULL, 10);
    if (errno || steps != target->steps)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"stale stop\"}\n");
        return;
    }
    unsigned long cursor = strtoul(start, NULL, 10);
    unsigned int index = (unsigned int)strtoul(ordinal, NULL, 10);
    DebugFrame frame;
    if (errno || cursor > INT_MAX || !dvm_debug_frame(target, index, &frame))
    {
        return;
    }
    DVM_DiagnosticLocation location;
    int pc = frame_location(target, &frame, index, &location);
    dvm_debug_watch_page(&frame, pc, steps, path, (size_t)cursor, output, capacity);
}


/* [GC:] EN/RU: Inspect only acknowledged frozen publications; helper never runs source Prog.
 * Исследовать только acknowledged frozen publication; helper не исполняет source Prog. */
void dvm_debug_inspect(DebugTarget *target, const char *command, char *output, size_t capacity)
{
    char operation[24];
    char name[8];
    char extra;
    int pid;
    unsigned int index;
    unsigned int count;
    unsigned long long slot = 0;
    unsigned long long offset;
    DebugFrame frame;
    if (!target->native_ready || !target->requested)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"not retained\"}\n");
        return;
    }
    if (!dvm_debug_inspector_enter())
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"inspector unavailable\"}\n");
        return;
    }
    __atomic_fetch_add(&dvm_debug_service.inspections, 1, __ATOMIC_RELAXED);
    snprintf(output, capacity, "{\"ok\":false,\"error\":\"invalid region or command\"}\n");
    if (!strncmp(command, "migration-frame ", 16) || !strncmp(command, "migration-code ", 15) ||
        !strncmp(command, "migration-state ", 16))
    {
        dvm_migration_source_inspect(target, command, output, capacity);
        dvm_debug_inspector_leave();
        return;
    }
    if (!strcmp(command, "census") || !strncmp(command, "census ", 7))
    {
        dvm_debug_census(target, output, capacity);
        dvm_debug_inspector_leave();
        return;
    }
    if (sscanf(command, "locals %d %u %c", &pid, &index, &extra) == 2 && !strncmp(command, "locals ", 7) &&
        dvm_debug_frame(target, index, &frame))
    {
        locals(&frame, target->steps, output, capacity);
    }
    else if (sscanf(command, "watch %d %u %c", &pid, &index, &extra) == 2 && !strncmp(command, "watch ", 6) &&
        dvm_debug_frame(target, index, &frame))
    {
        DVM_DiagnosticLocation location;
        int pc = frame_location(target, &frame, index, &location);
        dvm_debug_watch(&frame, index, pc, target->steps, writable_stop(target), output, capacity);
    }
    else if (!strncmp(command, "watch-page ", 11))
    {
        const char *arguments = strchr(command + 11, ' ');
        if (arguments)
        {
            page_watch(target, arguments, output, capacity);
        }
    }
    else if (!strncmp(command, "watch-edit ", 11))
    {
        const char *arguments = strchr(command + 11, ' ');
        if (arguments)
        {
            edit_watch(target, arguments, output, capacity);
        }
    }
    else if (sscanf(command, "backtrace %d %u %c", &pid, &index, &extra) == 2 && !strncmp(command, "backtrace ", 10) &&
        dvm_debug_frame(target, index, &frame))
    {
        trace_frame(target, &frame, index, output, capacity);
    }
    else
    {
        int object = !strncmp(command, "object ", 7);
        int valid;
        if (object)
        {
            valid = sscanf(command,
                           "%23s %d %7s %u %llu %llu %u %c",
                           operation,
                           &pid,
                           name,
                           &index,
                           &slot,
                           &offset,
                           &count,
                           &extra) == 7;
        }
        else
        {
            valid =
                sscanf(command, "%23s %d %7s %u %llu %u %c", operation, &pid, name, &index, &offset, &count, &extra) ==
                    6 &&
                !strcmp(operation, "read");
        }
        if (valid && dvm_debug_frame(target, index, &frame))
        {
            unsigned char bytes[64];
            char hex[129];
            size_t extent;
            int kind = 0;
            int result = read_bytes(&frame, name, object, slot, offset, count, bytes, &extent, &kind);
            if (result == 1)
            {
                unsigned int byte;
                for (byte = 0; byte < count; byte++)
                {
                    snprintf(hex + 2 * byte, 3, "%02x", bytes[byte]);
                }
                hex[2 * byte] = 0;
                snprintf(output,
                         capacity,
                         "{\"ok\":true,\"extent\":%lu,\"kind\":%d,\"hex\":\"%s\"}\n",
                         (unsigned long)extent,
                         kind,
                         hex);
            }
            else if (result < 0)
            {
                snprintf(output, capacity, "{\"ok\":false,\"error\":\"busy\"}\n");
            }
        }
    }
    dvm_debug_inspector_leave();
}
