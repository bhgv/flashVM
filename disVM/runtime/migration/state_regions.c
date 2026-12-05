/* Copyright (c) 2026 bhgv
 * EN: Validate all destination relocations and attach reference-counted graph edges.
 * RU: Проверить правки получателя и связать граф с учётом счётчиков ссылок.
 */
#include "lib9.h"
#include "interp.h"
#include "isa.h"
#include "heap_counts.h"
#include "state_restore.h"
#include <string.h>

/* EN/RU: Decode one edit before using either of its destinations. / Разобрать правку до доступа к целям. */
typedef struct RestoreFixup
{
    uint32_t at;
    uint32_t kind;
    uint32_t index;
    uint32_t offset;
} RestoreFixup;


/* EN: Read the repeated pointer map of a validated typed region.
 * RU: Прочитать повторяемую карту проверенной типизированной области. */
static int mapped(RestoreRegion region, size_t at)
{
    return region.type && region.type->size > 0 &&
        dvm_migration_mapped(region.type, at % (size_t)region.type->size);
}


/* EN: Resolve an input coordinate only after checking its complete domain.
 * RU: Разрешить входную координату только после проверки области назначения. */
static int fixup_value(const MigrationRestore *state, const RestoreResident *resident, const RestoreFixup *fixup, void **target)
{
    RestoreRegion region;
    switch (fixup->kind)
    {
    case MigrationStrong:
        if (fixup->index >= state->object_count || fixup->offset)
        {
            return 0;
        }
        *target = state->objects[fixup->index].value;
        return 1;
    case MigrationStrongMP:
        if (fixup->index || fixup->offset || !state->mp.data)
        {
            return 0;
        }
        *target = state->mp.data;
        return 1;
    case MigrationBorrowedObject:
    {
        if (!resident || fixup->index >= state->object_count || fixup->offset)
        {
            return 0;
        }
        const RestoreObject *object = &state->objects[fixup->index];
        if (object->kind != MigrationChannel && object->kind != MigrationChannelProxy &&
            object->kind != MigrationArray && object->kind != MigrationArrayView)
        {
            return 0;
        }
        *target = object->value;
        return 1;
    }
    case MigrationAddressMP:
        if (fixup->index)
        {
            return 0;
        }
        region = state->mp;
        break;
    case MigrationAddressFrame:
        if (!resident || fixup->index >= resident->frame_count)
        {
            return 0;
        }
        region = resident->frames[fixup->index].region;
        if (fixup->offset && fixup->offset < region.start)
        {
            return 0;
        }
        break;
    case MigrationAddressObject:
        if (fixup->index >= state->object_count)
        {
            return 0;
        }
        region = state->objects[fixup->index].region;
        break;
    case MigrationAddressPC:
    {
        Module *module = state->graph ?
            (fixup->index < state->image_count ? state->images[fixup->index].module : NULL) :
            (!fixup->index ? state->module : NULL);
        if (!module || fixup->offset >= (uint32_t)module->nprog)
        {
            return 0;
        }
        *target = module->prog + fixup->offset;
        return 1;
    }
    default:
        return 0;
    }
    if (!region.data || fixup->offset >= region.size)
    {
        return 0;
    }
    *target = region.data + fixup->offset;
    return 1;
}


/* [GC:] EN: The staging owner and its temporary registrations pin both endpoints.
 * RU: Оба конца удерживаются владельцем подготовки и временными корнями. */
static void set_reference(unsigned char *cell, void *target)
{
    void *old;
    memcpy(&old, cell, sizeof(old));
    if (target != H)
    {
        Heap *heap = D2H(target);
        dvm_runtime_heap_retain(&heap->ref);
        Setmark(heap);
    }
    memcpy(cell, &target, sizeof(target));
    destroy(old);
}


/* EN: Read and reject non-canonical or overlapping edits without touching destination memory.
 * RU: Отклонить некорректные и перекрывающиеся правки без доступа к памяти получателя. */
static int next_fixup(MigrationRead *cursor, RestoreRegion region, uint32_t previous, RestoreFixup *entry)
{
    static const unsigned char zero[sizeof(void *)];
    if (!dvm_migration_get(cursor, &entry->at) ||
        !dvm_migration_get(cursor, &entry->kind) ||
        !dvm_migration_get(cursor, &entry->index) ||
        !dvm_migration_get(cursor, &entry->offset) ||
        entry->at % sizeof(void *) || entry->at < previous ||
        entry->at > region.size || sizeof(void *) > region.size - entry->at ||
        memcmp(region.values + entry->at, zero, sizeof(zero)))
    {
        return 0;
    }
    int strong = entry->kind == MigrationStrong || entry->kind == MigrationStrongMP;
    return strong == mapped(region, entry->at);
}


/* EN: Patch one private region in validation or commit mode.
 * RU: Обработать приватную область в режиме проверки либо записи. */
static int region_values(MigrationRestore *state, const RestoreResident *resident, RestoreRegion region, int apply)
{
    MigrationRead fixups = {region.fixups, (size_t)region.count * 16};
    static const unsigned char zero[sizeof(void *)];
    if (region.size && !region.data)
    {
        return 0;
    }
    if (region.start && memcmp(region.values + REGRET * sizeof(WORD), zero, sizeof(zero)))
    {
        return 0;
    }
    if (apply && region.size)
    {
        size_t cursor = region.start;
        for (size_t i = region.start; i + sizeof(void *) <= region.size; i += sizeof(void *))
        {
            if (mapped(region, i))
            {
                memcpy(region.data + cursor, region.values + cursor, i - cursor);
                set_reference(region.data + i, H);
                cursor = i + sizeof(void *);
            }
        }
        memcpy(region.data + cursor, region.values + cursor, region.size - cursor);
    }
    uint32_t previous = region.start;
    for (uint32_t i = 0; i < region.count; i++)
    {
        RestoreFixup edit;
        void *target;
        if (!next_fixup(&fixups, region, previous, &edit) || !fixup_value(state, resident, &edit, &target))
        {
            return 0;
        }
        if (apply)
        {
            if (mapped(region, edit.at))
            {
                set_reference(region.data + edit.at, target);
            }
            else
            {
                memcpy(region.data + edit.at, &target, sizeof(target));
            }
        }
        previous = edit.at + sizeof(void *);
    }
    return 1;
}


/* EN: Validate every region before any graph edge is installed.
 * RU: Проверить все области до установки связей графа. */
int dvm_migration_restore_regions(MigrationRestore *state)
{
    for (int apply = 0; apply < 2; apply++)
    {
        if (!region_values(state, NULL, state->mp, apply))
        {
            return 0;
        }
        for (uint32_t r = 0; r < state->resident_count; r++)
        {
            const RestoreResident *resident = &state->residents[r];
            for (uint32_t i = 0; i < resident->frame_count; i++)
            {
                if (!region_values(state, resident, resident->frames[i].region, apply))
                {
                    return 0;
                }
            }
        }
        for (uint32_t i = 0; i < state->object_count; i++)
        {
            const RestoreObject *object = &state->objects[i];
            if (object->kind != MigrationModuleLink && object->kind != MigrationNativeLink &&
                object->kind != MigrationChannel && object->kind != MigrationChannelProxy &&
                object->kind != MigrationRemoteLink &&
                !region_values(state, NULL, object->region, apply))
            {
                return 0;
            }
        }
    }
    return 1;
}


/* EN/RU: See state_restore.h. / См. state_restore.h. */
void dvm_migration_discard_region(RestoreRegion region)
{
    if (!region.data || !region.type)
    {
        return;
    }
    for (size_t i = region.start; i + sizeof(void *) <= region.size; i += sizeof(void *))
    {
        if (mapped(region, i))
        {
            set_reference(region.data + i, H);
        }
    }
}
