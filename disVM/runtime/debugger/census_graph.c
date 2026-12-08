/* Copyright (c) 2026 bhgv
 * EN: Read GC maps under one temporary incoming-edge guard set; never mark/retain.
 * RU: Читать GC maps под временным набором incoming-edge guards; без mark/retain.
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
#include "census.h"
#include "frames.h"
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern Pool *heapmem; /* All observed objects remain held by their original guarded owners. */

static int watcharray(DebugCensus *census, const Array *array); /* Optional scalar Watch projection below. */


/* EN: Classify a guarded heap header in the census category order.
 * RU: Определить категорию защищённого заголовка кучи в порядке census. */
static unsigned int kind_of(Type *type)
{
    return type == &Tarray                               ? 0
           : type == &Tstring                            ? 1
           : type == &Tlist                              ? 2
           : type == &Tchannel                           ? 3
           : type == &Tmodlink                           ? 4
           : type && type != H && type->mark == markheap ? 5
                                                         : 6;
}


/* [GC:] EN/RU: Extend read guards without waiting; contention is an explicit retry result.
 * Расширить read guards без ожидания; contention — явный retry result. */
static int guard(DebugCensus *census, void *address, size_t size)
{
    DVM_CellResult result = dvm_range_access_extend(&census->access, address, size);
    if (result != DVM_CELL_ACQUIRED)
    {
        census->flags |= result == DVM_CELL_BUSY ? 4 : 8;
    }
    return result == DVM_CELL_ACQUIRED;
}


/* [GC:] EN: Capture a rooted pointer under its source-cell guard. The full incoming
 * chain remains locked until query end, so identity cannot be freed/reused mid-scan.
 * RU: Снять rooted pointer под source-cell guard. Вся incoming chain остаётся
 * закрыта до конца query: identity не может быть freed/reused во время scan. */
int dvm_debug_census_field(DebugCensus *census, void *cell, int root)
{
    void *value;
    unsigned int slot;
    Type *type;
    unsigned int kind;
    ulong bytes;
    if (census->fields == CENSUS_FIELDS)
    {
        census->flags |= 2;
        return 0;
    }
    if (!guard(census, cell, sizeof(value)))
    {
        return 0;
    }
    census->fields++;
    memcpy(&value, cell, sizeof(value));
    if (!value || value == H)
    {
        return !census->edge || census->edge(census, cell, 0, 0);
    }
    census->roots += root != 0;
    slot = (unsigned int)(((uintptr_t)value >> 4) ^ ((uintptr_t)value >> 17)) & 511U;
    while (census->index[slot])
    {
        if (census->nodes[census->index[slot] - 1] == value)
        {
            return !census->edge || census->edge(census, cell, census->index[slot], kind_of(D2H(value)->t));
        }
        slot = (slot + 1) & 511U;
    }
    if (census->count == CENSUS_NODES)
    {
        census->flags |= 2;
        return 0;
    }
    type = D2H(value)->t;
    bytes = poolmsize(heapmem, D2H(value));
    if (bytes < sizeof(Heap))
    {
        census->flags |= 8;
        return 0;
    }
    kind = kind_of(type);
    census->nodes[census->count] = value;
    census->index[slot] = ++census->count;
    census->bytes += bytes;
    census->kinds[kind]++;
    census->kind_bytes[kind] += bytes;
    return !census->edge || census->edge(census, cell, census->count, kind);
}


/* [GC:] EN/RU: Bound descriptor/map/data geometry and charge every descriptor byte.
 * Ограничить descriptor/map/data geometry и учесть каждый descriptor byte. */
int dvm_debug_census_map(DebugCensus *census, Type *type, unsigned char *data, size_t extent, int root)
{
    int byte;
    if (!type || type == H || type->size < 0 || type->np < 0 || (size_t)type->size > extent ||
        (size_t)type->np > extent / (8 * sizeof(void *)) + (extent % (8 * sizeof(void *)) != 0))
    {
        census->flags |= 8;
        return 0;
    }
    for (byte = 0; byte < type->np; byte++)
    {
        unsigned int bit;
        if (census->maps++ == CENSUS_MAP_BYTES)
        {
            census->flags |= 2;
            return 0;
        }
        for (bit = 0; bit < 8; bit++)
        {
            size_t slot = (size_t)byte * 8 + bit;
            if (!(type->map[byte] & (0x80U >> bit)))
            {
                continue;
            }
            if (slot >= (size_t)type->size / sizeof(void *))
            {
                census->flags |= 8;
                return 0;
            }
            if (!dvm_debug_census_field(census, data + slot * sizeof(void *), root))
            {
                return 0;
            }
        }
    }
    return 1;
}


/* [GC:] EN: Follow GC-equivalent special edges or immutable mapped payloads.
 * Custom callbacks are never executed; unsupported kinds mark the census partial.
 * RU: Следовать GC-equivalent special edges либо immutable mapped payloads.
 * Custom callbacks не исполняются; unsupported kinds делают census partial. */
static int node(DebugCensus *census, void *value)
{
    Type *type = D2H(value)->t;
    size_t extent = poolmsize(heapmem, D2H(value)) - sizeof(Heap);
    if (type == &Tarray)
    {
        Array copy;
        size_t index;
        if (extent < sizeof(copy) || !guard(census, value, sizeof(copy)))
        {
            return 0;
        }
        memcpy(&copy, value, sizeof(copy));
        if (!dvm_debug_census_field(census, &((Array *)value)->root, 0))
        {
            return 0;
        }
        if (copy.root != H && copy.root != NULL)
        {
            return 1;
        }
        if (!copy.t || copy.t == H || copy.t->size < 0 || copy.len < 0 || copy.data != (uchar *)value + sizeof(Array) ||
            (copy.t->size && (size_t)copy.len > (extent - sizeof(Array)) / (size_t)copy.t->size))
        {
            census->flags |= 8;
            return 0;
        }
        if (!copy.t->np)
        {
            return !census->edge || watcharray(census, &copy);
        }
        for (index = 0; index < (size_t)copy.len; index++)
        {
            if (!dvm_debug_census_map(census, copy.t, copy.data + index * copy.t->size, copy.t->size, 0))
            {
                return 0;
            }
        }
        return 1;
    }
    if (type == &Tlist)
    {
        List *list = value;
        if (extent < offsetof(List, data) || !guard(census, value, offsetof(List, data)) ||
            !dvm_debug_census_field(census, &list->tail, 0))
        {
            return 0;
        }
        return !list->t || dvm_debug_census_map(census, list->t, (uchar *)list->data, extent - offsetof(List, data), 0);
    }
    if (type == &Tmodlink)
    {
        Modlink *link = value;
        if (extent < offsetof(Modlink, links) || !dvm_debug_census_field(census, &link->MP, 0))
        {
            return 0;
        }
        if (census->edge)
        {
            return 1; /* The original MP belongs to the module descriptor, not to this object. */
        }
        return !link->m || link->m == H || dvm_debug_census_field(census, &link->m->origmp, 0);
    }
    if (type == &Tstring || (type && type != H && type->mark == noptrs))
    {
        return 1;
    }
    if (type && type != H && type->mark == markheap)
    {
        return dvm_debug_census_map(census, type, value, extent, 0);
    }
    census->flags |= 16;
    return 1;
}


/* [GC:] EN/RU: Process each discovered identity once; no recursive C stack growth.
 * Обработать каждую identity один раз; без recursive C stack growth. */
void dvm_debug_census_graph(DebugCensus *census)
{
    unsigned int index;
    for (index = 0; index < census->count; index++)
    {
        census->parent = index + 1;
        if (!node(census, census->nodes[index]))
        {
            if (!census->flags)
            {
                census->flags = 8;
            }
            return;
        }
    }
}


typedef struct Watch
{
    const unsigned char *frame; /* Borrowed frozen frame base for relative labels. */
    unsigned int index;         /* Caller-visible frame ordinal. */
    char *bytes;                /* Output after the JSON header. */
    size_t used;                /* Complete graph records written so far. */
    size_t capacity;            /* Excludes room reserved for the closing fields. */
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
    char name[64], summary[64], target[16] = "-";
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
        if (!guard(census, element, width))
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
static int watch_edge(DebugCensus *census, const void *cell, unsigned int id, unsigned int kind)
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
            if (!guard(census, cell, sizeof(word)))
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


/* [GC:] EN: Copy one stopped frame's graph under the same guards as the heap
 * census. A busy read loses the whole snapshot. Size/opaque limits are explicit.
 * RU: Скопировать граф кадра под защитой census. При конфликте отбросить снимок
 * целиком. Ограничения размера и непрозрачных объектов сообщаются явно. */
void dvm_debug_watch(const DebugFrame *frame, unsigned int index, unsigned long steps, char *output, size_t capacity)
{
    static const char prefix[] = "{\"ok\":true,\"graph\":\""; /* Common row stream inside JSON. */
    const size_t trailer = 56; /* Partial flag, decimal instruction counter, delimiters and NUL. */
    DebugCensus census = {0};
    if (capacity < sizeof(prefix) + trailer)
    {
        return;
    }
    Watch watch = {frame->data, index, output + sizeof(prefix) - 1, 0, capacity - sizeof(prefix) - trailer};
    census.edge = watch_edge;
    census.client = &watch;
    DVM_CellResult result = dvm_managed_ranges_begin(NULL, 0, NULL, 0, &census.access);
    if (result != DVM_CELL_ACQUIRED)
    {
        census.flags = result == DVM_CELL_BUSY ? 4 : 8;
    }
    else
    {
        memcpy(output, prefix, sizeof(prefix));
        if (watch_roots(&census, frame))
        {
            dvm_debug_census_graph(&census);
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
    int partial = census.flags != 0 || (size_t)frame->type->size > NREG * IBY2WD + 32 * sizeof(WORD);
    snprintf(watch.bytes + watch.used, capacity - (size_t)(watch.bytes - output) - watch.used,
        "\",\"partial\":%s,\"steps\":%lu}\n", partial ? "true" : "false", steps);
}
