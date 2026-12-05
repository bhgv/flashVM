/* Copyright (c) 2026 bhgv
 * EN: Number objects and original Dis images reachable from retained source roots.
 * RU: Пронумеровать объекты и исходные образы Dis, достижимые из удержанных корней.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "vfs/live_ref_proxy.h"
#include "state_source.h"
#include "channel_grants.h"
#include "vfs/channel_proxy.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* EN: Validate a rooted managed object before borrowing its portable bytes.
 * RU: Проверить укоренённый объект перед заимствованием переносимых байтов. */
static int describe_object(Capture *capture, SourceObject *item, const void *value)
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
        if (payload < sizeof(*a) || dvm_live_array_backed(a) || !a->root || !a->t || a->t == H ||
            a->len < 0 || a->len > INT_MAX || a->t->size <= 0)
        {
            return 0;
        }
        if (a->root != H)
        {
            const Array *root = a->root;
            uintptr_t offset = (uintptr_t)a->data - (uintptr_t)root->data;
            if (D2H(root)->t != &Tarray || root->root != H || a->t != root->t ||
                offset > UINT32_MAX || offset % (unsigned)a->t->size ||
                offset / (unsigned)a->t->size > (uint64_t)root->len ||
                (uint64_t)a->len > (uint64_t)root->len - offset / (unsigned)a->t->size ||
                !dvm_migration_source_object(capture, root, &item->scope))
            {
                return 0;
            }
            item->kind = MigrationArrayView;
            item->descriptor = (uint32_t)offset;
            item->count = (uint32_t)a->len;
            return 1;
        }
        item->kind = MigrationArray;
        item->count = (uint32_t)a->len;
        size_t bytes = (size_t)a->len * (unsigned)a->t->size;
        uintptr_t offset = (uintptr_t)a->data - (uintptr_t)a;
        item->region = (SourceRegion){a->data, a->t, bytes, 0};
        return offset <= payload && bytes <= payload - offset && bytes <= UINT32_MAX;
    }
    if (type == &Tchannel)
    {
        return payload >= sizeof(Channel) && (dvm_call_channel_is_proxy((Channel *)value) ?
            dvm_migration_source_proxy(capture, item, value) : dvm_migration_source_channel(capture, item, value));
    }
    if (dvm_migration_source_is_fd(type))
    {
        return dvm_migration_source_fd(capture, item, value);
    }
    if (dvm_migration_source_grant(capture, item, value))
    {
        return 1;
    }
    if (type == &Tmodlink)
    {
        const Modlink *link = value;
        return payload >= offsetof(Modlink, links) && link->nlinks >= 0 &&
            (size_t)link->nlinks <= (payload - offsetof(Modlink, links)) / sizeof(Modl) &&
            dvm_migration_source_binding(capture, item, link);
    }
    if (type->free != freeheap || type->mark != markheap || type->size < 0 ||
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
int dvm_migration_source_object(Capture *capture, const void *value, uint32_t *index)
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
    if (!value || value == H || capture->count == UINT32_MAX || !describe_object(capture, &next, value))
    {
        free(next.binding.data);
        return 0;
    }
    if (capture->count == capture->capacity)
    {
        if (capture->capacity > SIZE_MAX / 2 / sizeof(next))
        {
            free(next.binding.data);
            return 0;
        }
        size_t capacity = capture->capacity ? capture->capacity * 2 : 16;
        SourceObject *storage = realloc(capture->objects, capacity * sizeof(next));
        if (!storage)
        {
            free(next.binding.data);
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
int dvm_migration_region_mapped(SourceRegion region, size_t offset)
{
    return region.type && region.type->size > 0 &&
        dvm_migration_mapped(region.type, offset % (size_t)region.type->size);
}
/* EN: Follow map edges only. Untyped addresses are handled after graph enumeration.
 * RU: Перейти только по карте GC. Нетипизированные адреса обработать после обхода. */
int dvm_migration_discover(Capture *capture, SourceRegion region)
{
    if (!region.type || !region.type->np)
    {
        return 1;
    }
    for (size_t offset = region.start; offset + sizeof(void *) <= region.size; offset += sizeof(void *))
    {
        if (!dvm_migration_region_mapped(region, offset))
        {
            continue;
        }
        const void *value;
        uint32_t index;
        memcpy(&value, region.data + offset, sizeof(value));
        if (value != H && !dvm_migration_source_object(capture, value, &index))
        {
            return 0;
        }
    }
    return 1;
}

/* EN: Number an exactly retained file image without conflating different loads.
 * RU: Пронумеровать сохранённый образ, различая независимые загрузки. */
int dvm_migration_source_image_id(Capture *capture, Module *image, uint32_t *index)
{
    for (size_t i = 0; i < capture->image_count; i++)
    {
        if (capture->images[i] == image)
        {
            *index = (uint32_t)i;
            return 1;
        }
    }
    if (!image || !image->prog || image->compiled || !image->migration_image || !image->migration_size ||
        image->migration_size > INT_MAX || capture->image_count == UINT32_MAX)
    {
        return 0;
    }
    if (capture->image_count == capture->image_capacity)
    {
        if (capture->image_capacity > SIZE_MAX / 2 / sizeof(*capture->images))
        {
            return 0;
        }
        size_t capacity = capture->image_capacity ? capture->image_capacity * 2 : 8;
        Module **table = realloc(capture->images, capacity * sizeof(*table));
        if (!table)
        {
            return 0;
        }
        capture->images = table;
        capture->image_capacity = capacity;
    }
    *index = (uint32_t)capture->image_count;
    capture->images[capture->image_count++] = image;
    return 1;
}


/* EN: Link known primitive and compiled descriptors to stable wire coordinates.
 * RU: Привязать встроенные и скомпилированные дескрипторы к координатам записи. */
int dvm_migration_source_type(Capture *capture, const Type *type, uint32_t *scope, uint32_t *index)
{
    static Type *const builtins[] = {&Tbyte, &Tword, &Tlong, &Treal, &Tptr};
    for (size_t i = 0; i < sizeof(builtins) / sizeof(*builtins); i++)
    {
        if (type == builtins[i])
        {
            *scope = UINT32_MAX;
            *index = MigrationByte - (uint32_t)i;
            return 1;
        }
    }
    for (size_t i = 0; i < capture->image_count; i++)
    {
        if (dvm_migration_type_index(capture->images[i], type, index))
        {
            *scope = (uint32_t)i;
            return 1;
        }
    }
    return 0;
}
