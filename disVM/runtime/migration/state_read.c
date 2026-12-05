/* Copyright (c) 2026 bhgv
 * EN: Decode exact image definitions and bounded records before graph construction.
 * RU: Разобрать точные образы и ограниченные записи до сборки графа.
 */
#include "lib9.h"
#include "dat.h"
#include "interp.h"
#include "isa.h"
#include "state_restore.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>


/* EN: Take the bounded values and relocation records without allocating from their lengths.
 * RU: Прочитать ограниченные значения и правки без аллокаций по входным размерам. */
int dvm_migration_read_region(MigrationRead *cursor, RestoreRegion *region)
{
    if (!dvm_migration_get(cursor, &region->size) ||
        !(region->values = dvm_migration_take(cursor, region->size)) ||
        !dvm_migration_get(cursor, &region->count) || region->count > region->size / sizeof(void *) ||
        region->count > cursor->size / 16)
    {
        return 0;
    }
    region->fixups = dvm_migration_take(cursor, (size_t)region->count * 16);
    return 1;
}


/* EN: Legacy image-only descriptor lookup.
 * RU: Поиск дескриптора в единственном образе прежнего формата. */
static Type *legacy_type(Module *module, uint32_t ordinal)
{
    return ordinal < (uint32_t)module->ntype ? module->type[ordinal] : NULL;
}


/* EN: Validate frame records against the staged image before reserving native stack memory.
 * RU: Проверить записи кадров по образу до выделения нативного стека. */
static int read_frames(MigrationRestore *state, RestoreResident *resident, MigrationRead *cursor)
{
    for (unsigned i = 0; i < resident->frame_count; i++)
    {
        RestoreFrame *frame = &resident->frames[i];
        uint32_t ordinal;
        if (!dvm_migration_get(cursor, &ordinal) || !dvm_migration_get(cursor, &frame->pc) ||
            !(frame->type = legacy_type(state->module, ordinal)) ||
            frame->pc >= (uint32_t)state->module->nprog || !dvm_migration_read_region(cursor, &frame->region) ||
            frame->region.size != (uint32_t)frame->type->size ||
            frame->region.size < NREG * sizeof(WORD) || (!i && frame->type != state->module->entryt))
        {
            return 0;
        }
        if (frame->type->np && (frame->type->map[0] & 0xf8))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Take exact parsed code first, then all structural records with bounded lengths.
 * RU: Сначала прочитать точный образ, затем все записи с проверенными размерами. */
static int read_legacy(MigrationRestore *state, const char *label, MigrationRead cursor)
{
    uint32_t abi, image_size, frames, objects, xpc;
    if (!dvm_migration_get(&cursor, &abi) || !abi || abi != dvm_migration_abi() ||
        !dvm_migration_get(&cursor, &image_size) || !image_size || image_size > INT_MAX ||
        !dvm_migration_get(&cursor, &frames) || !frames || frames > DVM_MIGRATION_FRAMES ||
        !dvm_migration_get(&cursor, &objects) || !dvm_migration_get(&cursor, &xpc))
    {
        return 0;
    }
    const unsigned char *image = dvm_migration_take(&cursor, image_size);
    if (!image || objects > cursor.size / 20 || objects > SIZE_MAX / sizeof(*state->objects))
    {
        return 0;
    }
    state->image = image;
    state->image_size = image_size;
    Dir metadata = {.length = image_size};
    state->module = parsemod((char *)label, (uchar *)image, image_size, &metadata);
    if (!state->module || state->module->compiled || !state->module->prog ||
        (xpc != UINT32_MAX && xpc >= (uint32_t)state->module->nprog))
    {
        return 0;
    }
    state->residents = calloc(1, sizeof(*state->residents));
    if (!state->residents)
    {
        return 0;
    }
    state->resident_count = 1;
    RestoreResident *resident = state->residents;
    resident->registers.xpc = xpc != UINT32_MAX ? state->module->prog + xpc : NULL;
    resident->parent = UINT32_MAX;
    resident->frames = calloc(frames, sizeof(*resident->frames));
    if (!resident->frames)
    {
        return 0;
    }
    resident->frame_count = frames;
    if (!dvm_migration_read_region(&cursor, &state->mp) || !read_frames(state, resident, &cursor))
    {
        return 0;
    }
    if (objects)
    {
        state->objects = calloc(objects, sizeof(*state->objects));
        if (!state->objects)
        {
            return 0;
        }
    }
    state->object_count = objects;
    for (uint32_t i = 0; i < objects; i++)
    {
        RestoreObject *object = &state->objects[i];
        if (!dvm_migration_get(&cursor, &object->kind) ||
            !dvm_migration_get(&cursor, &object->descriptor) ||
            !dvm_migration_get(&cursor, &object->count) || !dvm_migration_read_region(&cursor, &object->region))
        {
            return 0;
        }
    }
    return cursor.size == 0;
}


/* EN: Parse each exact definition separately so instantiated data can be shared by identity.
 * RU: Разобрать каждый точный образ отдельно для совместного использования данных. */
static int read_images(MigrationRestore *state, const char *label, MigrationRead *cursor, uint32_t count)
{
    if (!count || count > cursor->size / 5 || count > SIZE_MAX / sizeof(*state->images))
    {
        return 0;
    }
    state->images = calloc(count, sizeof(*state->images));
    if (!state->images)
    {
        return 0;
    }
    state->image_count = count;
    for (uint32_t i = 0; i < count; i++)
    {
        RestoreImage *image = &state->images[i];
        if (!dvm_migration_get(cursor, &image->size) || !image->size || image->size > INT_MAX ||
            !(image->bytes = dvm_migration_take(cursor, image->size)))
        {
            return 0;
        }
        Dir metadata = {.length = image->size};
        image->module = parsemod((char *)label, (uchar *)image->bytes, image->size, &metadata);
        if (!image->module || image->module->compiled || !image->module->prog)
        {
            return 0;
        }
    }
    state->module = state->images[0].module;
    state->image = state->images[0].bytes;
    state->image_size = state->images[0].size;
    return 1;
}


/* EN: Check ordered replay has unique, contiguous ranks in the private job.
 * RU: Проверить непрерывные неповторяющиеся номера ожиданий приватной задачи. */
static int validate_wait_order(MigrationRestore *state)
{
    unsigned char *seen = calloc(state->resident_count, 1);
    if (!seen)
    {
        return 0;
    }
    uint32_t highest = 0;
    for (uint32_t i = 0; i < state->resident_count; i++)
    {
        uint32_t rank = state->residents[i].wait_rank;
        if (rank)
        {
            if (rank > state->resident_count || seen[rank - 1])
            {
                free(seen);
                return 0;
            }
            seen[rank - 1] = 1;
            state->wait_count++;
            if (rank > highest)
            {
                highest = rank;
            }
        }
    }
    free(seen);
    return highest == state->wait_count;
}


#ifdef DVM_TERMINAL_LAUNCH
/* EN: Read the presentation descriptor before images. Check channel indices and path bytes.
 * RU: Прочитать описание предъявления перед образами. Проверить индексы каналов и байты пути. */
static int read_paired(MigrationRestore *state, MigrationRead *cursor, uint32_t objects)
{
    uint32_t length;
    if (!dvm_migration_get(cursor, &state->ui_input) || state->ui_input >= objects ||
        !dvm_migration_get(cursor, &state->ui_output) || state->ui_output >= objects ||
        state->ui_input == state->ui_output || !dvm_migration_get(cursor, &state->ui_fresh) ||
        state->ui_fresh > 1 || !dvm_migration_get(cursor, &length) || length >= sizeof(state->ui_document))
    {
        return 0;
    }
    const unsigned char *document = dvm_migration_take(cursor, length);
    if (!document || memchr(document, 0, length))
    {
        return 0;
    }
    memcpy(state->ui_document, document, length);
    state->ui_document[length] = 0;
    state->paired = 1;
    return 1;
}
#endif


/* EN: Copy counted graph records in the indicated version. Check relocations after allocation.
 * RU: Прочитать записи графа. Координаты правок проверяются после выделения. */
static int read_graph(MigrationRestore *state, const char *label, MigrationRead cursor, unsigned version)
{
    uint32_t abi, images, residents, objects;
    state->graph = 1;
    if (!dvm_migration_get(&cursor, &abi) || !abi || abi != dvm_migration_abi() ||
        !dvm_migration_get(&cursor, &images) ||
        !dvm_migration_get(&cursor, &residents) || !residents ||
        !dvm_migration_get(&cursor, &objects) || !objects)
    {
        return 0;
    }
    uint32_t flags = version == 4 ? DVM_CONT_PAIRED : 0U;
    if (version >= 5 && (!dvm_migration_get(&cursor, &flags) ||
        (flags & ~(DVM_CONT_PAIRED | DVM_CONT_SCRIPT_SCOPE | DVM_CONT_FILE_TABLES)) ||
        !dvm_migration_get(&cursor, &state->last_pid) || !state->last_pid || state->last_pid > INT_MAX))
    {
        return 0;
    }
    state->script_scope = (flags & DVM_CONT_SCRIPT_SCOPE) != 0;
    state->file_tables = (flags & DVM_CONT_FILE_TABLES) != 0;
    int paired = (flags & DVM_CONT_PAIRED) != 0;
#ifdef DVM_TERMINAL_LAUNCH
    if (paired && !read_paired(state, &cursor, objects))
    {
        return 0;
    }
#else
    if (paired)
    {
        return 0;
    }
#endif
    if (!read_images(state, label, &cursor, images) ||
        residents > cursor.size / 36 || residents > SIZE_MAX / sizeof(*state->residents))
    {
        return 0;
    }
    state->residents = calloc(residents, sizeof(*state->residents));
    if (!state->residents)
    {
        return 0;
    }
    state->resident_count = residents;
    for (uint32_t r = 0; r < residents; r++)
    {
        RestoreResident *resident = &state->residents[r];
        uint32_t frames;
        if (!dvm_migration_get(&cursor, &resident->parent) ||
            (r ? resident->parent >= r : resident->parent != UINT32_MAX) ||
            !dvm_migration_get(&cursor, &frames) || !frames || frames > DVM_MIGRATION_FRAMES ||
            !dvm_migration_get(&cursor, &resident->xpc) ||
            (version >= 3 && !dvm_migration_get(&cursor, &resident->wait_rank)))
        {
            return 0;
        }
        if (state->file_tables &&
            (!dvm_migration_get(&cursor, &resident->file_owner) || resident->file_owner > r ||
             !dvm_migration_get(&cursor, &resident->hidden_files) ||
             !dvm_migration_get(&cursor, &resident->reserved_files)))
        {
            return 0;
        }
        if (version >= 5 && (!dvm_migration_get(&cursor, &resident->guest_pid) ||
             resident->guest_pid <= (r ? state->residents[r - 1].guest_pid : 0U) ||
             resident->guest_pid > state->last_pid))
        {
            return 0;
        }
        const RestoreResident *selected = &state->residents[resident->file_owner];
        if (selected->file_owner != resident->file_owner || selected->hidden_files != resident->hidden_files ||
            selected->reserved_files != resident->reserved_files)
        {
            return 0;
        }
        resident->frames = calloc(frames, sizeof(*resident->frames));
        if (!resident->frames)
        {
            return 0;
        }
        resident->frame_count = frames;
        for (uint32_t i = 0; i < frames; i++)
        {
            RestoreFrame *frame = &resident->frames[i];
            if (!dvm_migration_get(&cursor, &frame->instance) || frame->instance >= objects ||
                !dvm_migration_get(&cursor, &frame->switched) || frame->switched > (i != 0) ||
                !dvm_migration_get(&cursor, &frame->ordinal) || !dvm_migration_get(&cursor, &frame->pc) ||
                !dvm_migration_read_region(&cursor, &frame->region))
            {
                return 0;
            }
        }
    }
    if ((version >= 3 && !validate_wait_order(state)) ||
        objects > cursor.size / 24 || objects > SIZE_MAX / sizeof(*state->objects))
    {
        return 0;
    }
    state->objects = calloc(objects, sizeof(*state->objects));
    if (!state->objects)
    {
        return 0;
    }
    state->object_count = objects;
    for (uint32_t i = 0; i < objects; i++)
    {
        RestoreObject *object = &state->objects[i];
        if (!dvm_migration_get(&cursor, &object->kind) ||
            !dvm_migration_get(&cursor, &object->scope) ||
            !dvm_migration_get(&cursor, &object->descriptor) ||
            !dvm_migration_get(&cursor, &object->count) ||
            !dvm_migration_read_region(&cursor, &object->region))
        {
            return 0;
        }
    }
    return cursor.size == 0;
}


/* EN/RU: Preserve reading of already captured DVMCONT1 snapshots. / Читать уже созданные снимки DVMCONT1. */
int dvm_migration_read_state(MigrationRestore *state, const char *label, MigrationRead cursor)
{
    const unsigned char *magic = dvm_migration_take(&cursor, sizeof(DVM_MIGRATION_MAGIC) - 1);
    if (!magic)
    {
        return 0;
    }
    if (!memcmp(magic, DVM_MIGRATION_GRAPH, sizeof(DVM_MIGRATION_GRAPH) - 1))
    {
        return read_graph(state, label, cursor, 2);
    }
    if (!memcmp(magic, DVM_MIGRATION_ORDERED, sizeof(DVM_MIGRATION_ORDERED) - 1))
    {
        return read_graph(state, label, cursor, 3);
    }
    if (!memcmp(magic, DVM_MIGRATION_IDENTITIES, sizeof(DVM_MIGRATION_IDENTITIES) - 1))
    {
        return read_graph(state, label, cursor, 5);
    }
#ifdef DVM_TERMINAL_LAUNCH
    if (!memcmp(magic, DVM_MIGRATION_PAIRED, sizeof(DVM_MIGRATION_PAIRED) - 1))
    {
        return read_graph(state, label, cursor, 4);
    }
#endif
    return !memcmp(magic, DVM_MIGRATION_MAGIC, sizeof(DVM_MIGRATION_MAGIC) - 1) &&
        read_legacy(state, label, cursor);
}
