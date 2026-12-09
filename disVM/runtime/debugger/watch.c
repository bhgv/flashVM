/* Copyright (c) 2026 bhgv
 * EN: Copy bounded Watch snapshots from retained frames and guarded edges.
 * RU: Скопировать ограниченные снимки Watch из удержанных кадров и защищённых ссылок.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "pool.h"
#include "heap_pool.h"
#include "managed_owner.h"
#include "kernel.h"
#include "internal.h"
#include "census.h"
#include "frames.h"
#include "symbols.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern Pool *heapmem; /* Payloads stay pinned by the guarded incoming chain. */


typedef struct Watch
{
    const unsigned char *frame; /* Borrowed frozen frame base for relative labels. */
    unsigned int index;         /* Caller-visible frame ordinal. */
    char *bytes;                /* Output after the JSON header. */
    size_t used;                /* Complete graph records written so far. */
    size_t capacity;            /* Excludes room reserved for the closing fields. */
    const SblMap *symbols;      /* Borrowed symbol map for indexed type declarations. */
    const SblType *types[CENSUS_NODES]; /* Declared types for queued guarded heap identities. */
    const SblType *reference;   /* Type of the incoming edge being copied. */
    const char *label;          /* Borrowed named field or explicit index for that edge. */
    unsigned int inline_id;     /* Last synthetic inline identity, beyond the heap identity range. */
} Watch;


/* EN: Encode one short ASCII label or scalar so record delimiters stay literal.
 * RU: Закодировать подпись или скаляр ASCII, сохраняя буквальные разделители. */
static void hex(char *to, const char *from)
{
    static const char digits[] = "0123456789abcdef"; /* Hexadecimal character map. */
    while (*from)
    {
        unsigned char byte = (unsigned char)*from++;
        *to++ = digits[byte >> 4];
        *to++ = digits[byte & 15];
    }
    *to = 0;
}


/* EN: Append a copied Watch label and value, retaining only snapshot-local IDs.
 * RU: Дописать скопированную подпись и значение Watch с номерами внутри снимка. */
static int watch_row(DebugCensus *census, const char *label, unsigned int id, const char *type, const char *value)
{
    Watch *watch = census->client;
    unsigned int parent = census->parent;
    char name[81], summary[81], target[16] = "-";
    if (strlen(label) > (sizeof(name) - 1) / 2 || strlen(value) > (sizeof(summary) - 1) / 2)
    {
        census->flags |= 2;
        return 1;
    }
    hex(name, label);
    hex(summary, value);
    if (id)
    {
        snprintf(target, sizeof(target), "o%u", id);
    }
    int count = snprintf(watch->bytes + watch->used, watch->capacity - watch->used,
        "%s%c%u %s %s %s %s", watch->used ? ";" : "", parent ? 'o' : 'f',
        parent ? parent : watch->index, target, type, name, summary[0] ? summary : "-");
    if (count < 0 || (size_t)count >= watch->capacity - watch->used)
    {
        census->flags |= 2;
        return 0;
    }
    watch->used += (size_t)count;
    return 1;
}


/* EN: Append one ordinary frame or object slot under its checked relative offset.
 * RU: Дописать поле кадра или объекта с проверенным относительным смещением. */
static int watch_field(DebugCensus *census, const void *cell, unsigned int id, const char *type, const char *value)
{
    Watch *watch = census->client;
    unsigned int parent = census->parent;
    const void *base = parent ? census->nodes[parent - 1] : watch->frame;
    char label[32];
    snprintf(label, sizeof(label), "+%llu", (unsigned long long)((uintptr_t)cell - (uintptr_t)base));
    return watch_row(census, label, id, type, value);
}


/* [GC:] EN: Copy bounded byte/word elements from an already validated owning array.
 * RU: Скопировать ограниченное число байтов и слов проверенного владеющего массива. */
static int watcharray(DebugCensus *census, const Array *array)
{
    enum { WatchArrayElements = 32 }; /* Per-array initial snapshot budget. */
    size_t width = (size_t)array->t->size;
    if (width != sizeof(uchar) && width != sizeof(UWORD))
    {
        census->flags |= 16;
        return 1;
    }
    for (size_t index = 0; index < (size_t)array->len && index < WatchArrayElements; ++index)
    {
        uchar *element = array->data + index * width;
        if (!dvm_debug_census_guard(census, element, width))
        {
            return 0;
        }
        UWORD word;
        if (width == sizeof(uchar))
        {
            word = *element;
        }
        else
        {
            memcpy(&word, element, sizeof(word));
        }
        char label[24];
        char value[24];
        snprintf(label, sizeof(label), "[%zu]", index);
        snprintf(value, sizeof(value), "0x%llx", (unsigned long long)word);
        if (!watch_row(census, label, 0, width == sizeof(uchar) ? "byte" : "word", value))
        {
            return 0;
        }
    }
    if (array->len > WatchArrayElements)
    {
        census->flags |= 2;
    }
    return 1;
}


/* EN: Render an observed strong edge, including an explicit nil cell.
 * RU: Записать наблюдаемую сильную ссылку, в том числе явный nil. */
static int raw_edge(DebugCensus *census, const void *cell, unsigned int id, unsigned int kind)
{
    static const char *const types[] = {"array", "string", "list", "channel", "module", "record", "opaque"};
    return watch_field(census, cell, id, id ? types[kind] : "nil", "");
}


/* [GC:] EN: Read guarded Dis locals. Pointer subwords are never shown as scalars.
 * RU: Прочитать защищённые локальные поля Dis без выдачи частей указателя как числа. */
static int watch_roots(DebugCensus *census, const DebugFrame *frame)
{
    size_t extent = (size_t)frame->type->size;
    size_t offset = NREG * IBY2WD;
    size_t end = offset + 32 * sizeof(WORD);
    for (; offset + sizeof(WORD) <= extent && offset < end; offset += sizeof(WORD))
    {
        size_t slot = offset / sizeof(void *);
        void *cell = frame->data + offset;
        if (slot / 8 < (size_t)frame->type->np && (frame->type->map[slot / 8] & (0x80U >> (slot % 8))))
        {
            if (offset % sizeof(void *) == 0 &&
                (extent - offset < sizeof(void *) || !dvm_debug_census_field(census, cell, 1)))
            {
                return 0;
            }
        }
        else
        {
            UWORD word;
            char value[24];
            if (!dvm_debug_census_guard(census, cell, sizeof(word)))
            {
                return 0;
            }
            memcpy(&word, cell, sizeof(word));
            snprintf(value, sizeof(value), "0x%llx", (unsigned long long)word);
            if (!watch_field(census, cell, 0, "word", value))
            {
                return 0;
            }
        }
    }
    return 1;
}


#include "watch_types.inc"
#include "watch_location.inc"
#include "watch_condition.inc"
#include "watch_text_edit.inc"
#include "watch_edit.inc"
#include "watch_page.inc"


/* [GC:] EN: Copy one stopped frame's graph under the same guards as the heap
 * census. A busy read loses the whole snapshot. Size/opaque limits are explicit.
 * RU: Скопировать граф кадра под защитой census. При конфликте отбросить снимок
 * целиком. Ограничения размера и непрозрачных объектов сообщаются явно. */
void dvm_debug_watch(const DebugFrame *frame, unsigned int index, int pc, unsigned long steps, int writable,
                     char *output, size_t capacity)
{
    static const char prefix[] = "{\"ok\":true,\"graph\":\""; /* Common row stream inside JSON. */
    const size_t trailer = 80; /* Partial and writable flags, stop counter, delimiters and NUL. */
    DebugCensus census = {0};
    if (capacity < sizeof(prefix) + trailer)
    {
        return;
    }
    Watch watch = {.frame = frame->data, .index = index, .bytes = output + sizeof(prefix) - 1,
        .capacity = capacity - sizeof(prefix) - trailer, .inline_id = CENSUS_NODES};
    const SblMap *symbols = dvm_debug_module_symbols(frame->module->m);
    watch.symbols = symbols;
    int typed = pc >= 0 && sblmap_slots(symbols, pc) != 0;
    census.edge = typed ? typed_edge : raw_edge;
    census.array = watcharray;
    census.client = &watch;
    DVM_CellResult result = dvm_managed_ranges_begin(NULL, 0, NULL, 0, &census.access);
    if (result != DVM_CELL_ACQUIRED)
    {
        census.flags = result == DVM_CELL_BUSY ? 4 : 8;
    }
    else
    {
        memcpy(output, prefix, sizeof(prefix));
        if (typed ? typed_roots(&census, frame, symbols, pc) : watch_roots(&census, frame))
        {
            if (typed)
            {
                typed_graph(&census);
            }
            else
            {
                dvm_debug_census_graph(&census);
            }
        }
        else if (!census.flags)
        {
            census.flags = 8;
        }
        if (!dvm_range_access_end(&census.access))
        {
            abort();
        }
    }
    if (census.flags & (4 | 8))
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"%s\"}\n", census.flags & 4 ? "busy" : "invalid graph");
        return;
    }
    int partial = census.flags != 0 || (!typed && (size_t)frame->type->size > NREG * IBY2WD + 32 * sizeof(WORD));
    snprintf(watch.bytes + watch.used, capacity - (size_t)(watch.bytes - output) - watch.used,
        "\",\"partial\":%s,\"steps\":%lu,\"writable\":%s}\n",
        partial ? "true" : "false", steps, typed && writable ? "true" : "false");
}
