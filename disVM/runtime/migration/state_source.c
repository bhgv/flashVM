/* Copyright (c) 2026 bhgv
 * EN: Capture owning references, logical registers and interior relocations from a frozen Dis owner.
 * RU: Снять сильные ссылки, логические регистры и внутренние адреса остановленного владельца Dis.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "vfs/live_ref_proxy.h"
#include "state.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* EN/RU: Rooted bytes and an optional repeated pointer map. / Укоренённые байты и необязательная повторяемая карта. */
typedef struct SourceRegion
{
    const unsigned char *data;
    const Type *type;
    size_t size;
    size_t start;
} SourceRegion;
/* EN/RU: Object identity stays local; all outgoing links use object indices.
 * Идентичность локальна; исходящие ссылки передаются по индексам. */
typedef struct SourceObject
{
    const void *value;
    SourceRegion region;
    uint32_t kind;
    uint32_t descriptor;
    uint32_t count;
} SourceObject;
/* EN/RU: All regions are borrowed through the paused owner. / Все области заимствованы у остановленного владельца. */
typedef struct Capture
{
    const DebugTarget *target;
    Module *module;
    DebugFrame frames[DVM_MIGRATION_FRAMES]; /* Innermost to outermost. */
    unsigned frame_count;
    SourceRegion mp;
    SourceObject *objects;
    size_t count;
    size_t capacity;
} Capture;
/* EN: Identify a real instruction in this module's retained original text.
 * RU: Определить реальную инструкцию в исходном коде этого модуля. */
static int pc_index(const Module *module, const void *pc, uint32_t *index)
{
    uintptr_t begin = (uintptr_t)module->prog, address = (uintptr_t)pc;
    if (address < begin || (address - begin) % sizeof(Inst) ||
        (address - begin) / sizeof(Inst) >= (size_t)module->nprog)
    {
        return 0;
    }
    *index = (address - begin) / sizeof(Inst);
    return 1;
}
/* EN: Use only descriptors constructed by this exact compiled image.
 * RU: Использовать только дескрипторы из точного загруженного образа. */
static int type_index(const Module *module, const Type *type, uint32_t *index)
{
    for (int i = 0; i < module->ntype; i++)
    {
        if (module->type[i] == type)
        {
            *index = (uint32_t)i;
            return 1;
        }
    }
    return 0;
}
/* EN/RU: Resolve array cell descriptors without copying native Type addresses.
 * Разрешить дескрипторы элементов без копирования адресов Type. */
static int element_index(const Module *module, const Type *type, uint32_t *index)
{
    if (type == &Tbyte)
    {
        *index = MigrationByte;
    }
    else if (type == &Tword)
    {
        *index = MigrationWord;
    }
    else if (type == &Tlong)
    {
        *index = MigrationBig;
    }
    else if (type == &Treal)
    {
        *index = MigrationReal;
    }
    else if (type == &Tptr)
    {
        *index = MigrationPointer;
    }
    else
    {
        return type_index(module, type, index);
    }
    return 1;
}
/* EN: Reject unfinished FRAME, native builtins and cross-module caller chains.
 * RU: Отклонить незавершённый FRAME, нативный вызов и межмодульные кадры. */
static int capture_frames(Capture *capture)
{
    const REG *r = &capture->target->registers;
    Modlink *link = r->M;
    const uchar *end = r->SP, *allocation = r->TS, *extent = r->EX;
    if (!link || link == H || !link->prog || link->compiled || !link->m ||
        link->m->prog != link->prog || !link->m->migration_image || r->MP != link->MP)
    {
        return 0;
    }
    capture->module = link->m;
    for (unsigned i = 0; i < DVM_MIGRATION_FRAMES; i++)
    {
        DebugFrame *frame = &capture->frames[i];
        uint32_t pc, ordinal;
        if (!dvm_debug_frame(capture->target, i, frame) || frame->module != link ||
            !pc_index(capture->module, frame->pc, &pc) ||
            !type_index(capture->module, frame->type, &ordinal) ||
            frame->type->size < NREG * (int)sizeof(WORD) ||
            (uintptr_t)frame->data % sizeof(void *) || (uintptr_t)frame->data > (uintptr_t)end ||
            (uintptr_t)end - (uintptr_t)frame->data != (unsigned)frame->type->size ||
            (uintptr_t)end > (uintptr_t)allocation)
        {
            return 0;
        }
        const Frame *header = (const Frame *)frame->data;
        if (header->mr)
        {
            return 0;
        }
        capture->frame_count++;
        end = frame->data;
        if (!header->t)
        {
            const Stkext *stack = (const Stkext *)extent;
            if (!extent || stack->reg.tos.fu != frame->data || stack->reg.TR != frame->type)
            {
                return 0;
            }
            extent = stack->reg.EX;
            allocation = stack->reg.TS;
            end = stack->reg.SP;
        }
        if (!header->fp)
        {
            return !extent && !end && !header->lr && frame->type == capture->module->entryt;
        }
    }
    return 0;
}
/* EN: Validate a rooted managed object before borrowing its portable bytes.
 * RU: Проверить укоренённый объект перед заимствованием переносимых байтов. */
static int describe_object(const Capture *capture, SourceObject *item, const void *value)
{
    const Heap *heap = D2H(value);
    int block = hmsize((void *)heap);
    const Type *type = heap->t;
    if (block < (int)sizeof(Heap) || !type || type == H)
    {
        return 0;
    }
    size_t payload = block - sizeof(Heap);
    item->value = value;
    if (type == &Tstring)
    {
        const String *s = value;
        if (payload < sizeof(*s) || s->len == INT_MIN)
        {
            return 0;
        }
        size_t length = s->len < 0 ? (size_t)-s->len * sizeof(Rune) : (size_t)s->len;
        item->kind = s->len < 0 ? MigrationRunes : MigrationString;
        item->region = (SourceRegion){(const unsigned char *)s->Sascii, NULL, length, 0};
        return length <= payload - offsetof(String, data);
    }
    if (type == &Tarray)
    {
        const Array *a = value;
        if (payload < sizeof(*a) || dvm_live_array_backed(a) || (a->root && a->root != H) || !a->t || a->t == H ||
            a->len < 0 || a->len > INT_MAX || a->t->size <= 0 ||
            !element_index(capture->module, a->t, &item->descriptor))
        {
            return 0;
        }
        item->kind = MigrationArray;
        item->count = (uint32_t)a->len;
        size_t bytes = (size_t)a->len * (unsigned)a->t->size;
        uintptr_t offset = (uintptr_t)a->data - (uintptr_t)a;
        item->region = (SourceRegion){a->data, a->t, bytes, 0};
        return offset <= payload && bytes <= payload - offset && bytes <= UINT32_MAX;
    }
    if (type == &Tmodlink)
    {
        const Modlink *link = value;
        int ordinal = dvm_migration_import(&capture->target->migration, capture->module, link);
        if (payload < offsetof(Modlink, links) || ordinal < 0 || link->prog || link->MP != H ||
            !link->m || strcmp(link->m->path, "$Sys") != 0)
        {
            return 0;
        }
        item->kind = MigrationSys;
        item->descriptor = (uint32_t)ordinal;
        return 1;
    }
    if (!type_index(capture->module, type, &item->descriptor) || type->size < 0 ||
        (size_t)type->size > payload)
    {
        return 0;
    }
    item->kind = MigrationRecord;
    item->region = (SourceRegion){value, type, (size_t)type->size, 0};
    return 1;
}
/* EN: Intern one strong object by local identity, preserving aliases and cycles.
 * RU: Назначить один индекс сильному объекту, сохраняя общие ссылки и циклы. */
static int object_index(Capture *capture, const void *value, uint32_t *index)
{
    for (size_t i = 0; i < capture->count; i++)
    {
        if (capture->objects[i].value == value)
        {
            *index = (uint32_t)i;
            return 1;
        }
    }
    SourceObject next = {0};
    if (capture->count == UINT32_MAX || !describe_object(capture, &next, value))
    {
        return 0;
    }
    if (capture->count == capture->capacity)
    {
        if (capture->capacity > SIZE_MAX / 2 / sizeof(next))
        {
            return 0;
        }
        size_t capacity = capture->capacity ? capture->capacity * 2 : 16;
        SourceObject *storage = realloc(capture->objects, capacity * sizeof(next));
        if (!storage)
        {
            return 0;
        }
        capture->capacity = capacity;
        capture->objects = storage;
    }
    *index = (uint32_t)capture->count;
    capture->objects[capture->count++] = next;
    return 1;
}
/* EN/RU: Apply a repeated array element map or a single region map. / Применить карту элемента массива или области. */
static int mapped(SourceRegion region, size_t offset)
{
    return region.type && region.type->size > 0 &&
        dvm_migration_mapped(region.type, offset % (size_t)region.type->size);
}
/* EN: Follow map edges only. Untyped addresses are handled after graph enumeration.
 * RU: Перейти только по карте GC. Нетипизированные адреса обработать после обхода. */
static int discover(Capture *capture, SourceRegion region)
{
    if (!region.type || !region.type->np)
    {
        return 1;
    }
    for (size_t offset = region.start; offset + sizeof(void *) <= region.size; offset += sizeof(void *))
    {
        if (!mapped(region, offset))
        {
            continue;
        }
        const void *value;
        uint32_t index;
        memcpy(&value, region.data + offset, sizeof(value));
        if (value != H && value != capture->mp.data && (!value || !object_index(capture, value, &index)))
        {
            return 0;
        }
    }
    return 1;
}
/* EN/RU: Borrow one frame's data beyond the native header. / Заимствовать данные кадра после нативного заголовка. */
static SourceRegion frame_region(const DebugFrame *frame)
{
    return (SourceRegion){frame->data, frame->type, (size_t)frame->type->size, sizeof(Frame)};
}
/* EN: Express an interior address as a region offset.
 * RU: Выразить внутренний адрес как смещение в области. */
static int displacement(const void *value, SourceRegion region, uint32_t *offset)
{
    uintptr_t at = (uintptr_t)value - (uintptr_t)region.data;
    if (!region.data || at < region.start || at >= region.size)
    {
        return 0;
    }
    *offset = (uint32_t)at;
    return 1;
}
/* EN: Replace proven addresses with domain-relative coordinates.
 * RU: Заменить установленные адреса координатами внутри области. */
static int relocate(const Capture *capture, const void *value, int address, uint32_t *kind,
    uint32_t *index, uint32_t *offset)
{
    if (address == DVM_MIG_PC)
    {
        *kind = MigrationAddressPC;
        return pc_index(capture->module, value, offset);
    }
    if (address != DVM_MIG_FRAME && displacement(value, capture->mp, offset))
    {
        *kind = MigrationAddressMP;
        return 1;
    }
    for (unsigned i = 0; i < capture->frame_count; i++)
    {
        SourceRegion frame = frame_region(&capture->frames[i]);
        if (address == DVM_MIG_FRAME ? value == frame.data : displacement(value, frame, offset))
        {
            *kind = MigrationAddressFrame;
            *index = capture->frame_count - i - 1;
            return 1;
        }
    }
    if (address == DVM_MIG_FRAME)
    {
        /* EN/RU: FRAME's temporary borrows a retired frame and has no live address.
         * Временная ячейка FRAME указывает на уже завершённый кадр. */
        return 1;
    }
    for (size_t i = 0; i < capture->count; i++)
    {
        if (displacement(value, capture->objects[i].region, offset))
        {
            *kind = MigrationAddressObject;
            *index = (uint32_t)i;
            return 1;
        }
    }
    return 0;
}
/* EN: Emit an entire region with zeroed address cells followed by sorted relocations.
 * RU: Записать область с нулевыми адресными ячейками и отсортированными правками. */
static int emit_region(Capture *capture, MigrationBytes *wire, SourceRegion region)
{
    if (region.size > UINT32_MAX || !dvm_migration_put(wire, (uint32_t)region.size))
    {
        return 0;
    }
    size_t start = wire->size;
    /* EN/RU: Copy only the value part of a frame. / Копировать только значения кадра. */
    Frame empty = {0};
    if ((region.start && !dvm_migration_append(wire, &empty, region.start)) ||
        !dvm_migration_append(wire, region.data ? region.data + region.start : NULL, region.size - region.start))
    {
        return 0;
    }
    size_t length = wire->size;
    uint32_t count = 0;
    if (!dvm_migration_put(wire, 0))
    {
        return 0;
    }
    for (size_t at = region.start; at + sizeof(void *) <= region.size; at += sizeof(void *))
    {
        int strong = mapped(region, at);
        int address = dvm_migration_slot(&capture->target->migration, region.data + at);
        if (address < 0)
        {
            return 0;
        }
        if (!strong && !address)
        {
            if (region.start && at == REGRET * sizeof(WORD))
            {
                void *result;
                memcpy(&result, region.data + at, sizeof(result));
                if (result)
                {
                    return 0;
                }
            }
            continue;
        }
        void *value;
        uint32_t kind = 0, index = 0, offset = 0;
        memcpy(&value, region.data + at, sizeof(value));
        memset(wire->data + start + at, 0, sizeof(value));
        if (strong && value != H)
        {
            kind = value == capture->mp.data ? MigrationStrongMP : MigrationStrong;
            if (address || !value || (kind == MigrationStrong && !object_index(capture, value, &index)))
            {
                return 0;
            }
        }
        if (address && !relocate(capture, value, address, &kind, &index, &offset))
        {
            return 0;
        }
        if (kind)
        {
            if (!dvm_migration_put(wire, (uint32_t)at) || !dvm_migration_put(wire, kind) ||
                !dvm_migration_put(wire, index) || !dvm_migration_put(wire, offset))
            {
                return 0;
            }
            count++;
        }
    }
    for (unsigned i = 0; i < 4; i++)
    {
        wire->data[length + i] = (unsigned char)(count >> (8 * i));
    }
    return 1;
}
/* EN: Serialize a completely enumerated graph and logical caller chain.
 * RU: Записать полностью пронумерованный граф и логическую цепочку вызовов. */
static int encode(Capture *capture, MigrationBytes *wire, uint32_t abi)
{
    Module *module = capture->module;
    uint32_t xpc = UINT32_MAX;
    if ((capture->target->registers.xpc && !pc_index(module, capture->target->registers.xpc, &xpc)) ||
        module->migration_size > INT_MAX ||
        !dvm_migration_append(wire, DVM_MIGRATION_MAGIC, sizeof(DVM_MIGRATION_MAGIC) - 1) ||
        !dvm_migration_put(wire, abi) ||
        !dvm_migration_put(wire, (uint32_t)module->migration_size) ||
        !dvm_migration_put(wire, capture->frame_count) ||
        !dvm_migration_put(wire, (uint32_t)capture->count) ||
        !dvm_migration_put(wire, xpc) ||
        !dvm_migration_append(wire, module->migration_image, module->migration_size) ||
        !emit_region(capture, wire, capture->mp))
    {
        return 0;
    }
    for (unsigned i = capture->frame_count; i > 0; i--)
    {
        const DebugFrame *frame = &capture->frames[i - 1];
        uint32_t pc, ordinal;
        if (!pc_index(module, frame->pc, &pc) || !type_index(module, frame->type, &ordinal) ||
            !dvm_migration_put(wire, ordinal) || !dvm_migration_put(wire, pc) ||
            !emit_region(capture, wire, frame_region(frame)))
        {
            return 0;
        }
    }
    for (size_t i = 0; i < capture->count; i++)
    {
        SourceObject object = capture->objects[i];
        if (!dvm_migration_put(wire, object.kind) || !dvm_migration_put(wire, object.descriptor) ||
            !dvm_migration_put(wire, object.count) || !emit_region(capture, wire, object.region))
        {
            return 0;
        }
    }
    return 1;
}
/* EN/RU: See state.h. / См. state.h. */
const char *dvm_migration_capture(const DebugTarget *target, MigrationBytes *wire)
{
    uint32_t abi = dvm_migration_abi();
    if (!abi || target->migration.failure)
    {
        return target->migration.failure ? target->migration.failure : "unsupported native layout";
    }
    if (target != dvm_debug_service.targets || target->next || !target->process || target->process->exval != H)
    {
        return "source requires one resident and no active exception";
    }
    Capture capture = {.target = target};
    if (!capture_frames(&capture))
    {
        return "source needs a complete local Dis stack";
    }
    const REG *r = &target->registers;
    if (r->MP != H)
    {
        if (!r->MP || !D2H(r->MP)->t || D2H(r->MP)->t == H)
        {
            return "invalid module data";
        }
        const Type *type = D2H(r->MP)->t;
        capture.mp = (SourceRegion){r->MP, type, (size_t)type->size, 0};
    }
    int valid = discover(&capture, capture.mp);
    for (unsigned i = 0; valid && i < capture.frame_count; i++)
    {
        valid = discover(&capture, frame_region(&capture.frames[i]));
    }
    for (size_t i = 0; valid && i < capture.count; i++)
    {
        valid = discover(&capture, capture.objects[i].region);
    }
    const char *failure = !valid ? "unsupported object in source roots" :
        !encode(&capture, wire, abi) ? "cannot encode source values or address relocations" : NULL;
    free(capture.objects);
    return failure;
}