/* Copyright (c) 2026 bhgv
 * EN: Decode the exact original Dis image and construct private destination roots.
 * RU: Разобрать исходный образ Dis и построить приватные корни на получателе.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "raise.h"
#include "isa.h"
#include "module_counts.h"
#include "root_registry.h"
#include "vfs/launch/runtime.h"
#include "vfs/module_adapter.h"
#include "state_restore.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

extern Prog *dvm_runtime_create_hosted_child(Modlink *, const REG *, DVM_LaunchHandoff *,
    const DVM_LaunchCompletion *);

/* EN: Take the bounded values and relocation records without allocating from their lengths.
 * RU: Прочитать ограниченные значения и правки без аллокаций по входным размерам. */
static int read_region(MigrationRead *cursor, RestoreRegion *region)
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


/* EN: Resolve an exact image type or a fixed scalar array element type.
 * RU: Разрешить точный тип образа или встроенный тип элемента массива. */
static Type *type_at(Module *module, uint32_t ordinal, int elements)
{
    if (ordinal < (uint32_t)module->ntype)
    {
        return module->type[ordinal];
    }
    if (!elements)
    {
        return NULL;
    }
    switch (ordinal)
    {
    case MigrationByte: return &Tbyte;
    case MigrationWord: return &Tword;
    case MigrationBig: return &Tlong;
    case MigrationReal: return &Treal;
    case MigrationPointer: return &Tptr;
    default: return NULL;
    }
}


/* EN: Validate frame records against the staged image before reserving native stack memory.
 * RU: Проверить записи кадров по образу до выделения нативного стека. */
static int read_frames(MigrationRestore *state, MigrationRead *cursor)
{
    for (unsigned i = 0; i < state->frame_count; i++)
    {
        RestoreFrame *frame = &state->frames[i];
        uint32_t ordinal;
        if (!dvm_migration_get(cursor, &ordinal) || !dvm_migration_get(cursor, &frame->pc) ||
            !(frame->type = type_at(state->module, ordinal, 0)) ||
            frame->pc >= (uint32_t)state->module->nprog || !read_region(cursor, &frame->region) ||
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
static int read_state(MigrationRestore *state, const char *label, MigrationRead cursor)
{
    uint32_t abi, image_size, frames, objects, xpc;
    const unsigned char *magic = dvm_migration_take(&cursor, sizeof(DVM_MIGRATION_MAGIC) - 1);
    if (!magic || memcmp(magic, DVM_MIGRATION_MAGIC, sizeof(DVM_MIGRATION_MAGIC) - 1) ||
        !dvm_migration_get(&cursor, &abi) || !abi || abi != dvm_migration_abi() ||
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
    state->registers.xpc = xpc != UINT32_MAX ? state->module->prog + xpc : NULL;
    state->frame_count = frames;
    if (!read_region(&cursor, &state->mp) || !read_frames(state, &cursor))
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
            !dvm_migration_get(&cursor, &object->count) || !read_region(&cursor, &object->region))
        {
            return 0;
        }
    }
    return cursor.size == 0;
}


/* EN: Allocate fresh native stack extents, with no imported native frame headers.
 * RU: Выделить новые сегменты стека без импортированных нативных заголовков. */
static int allocate_stack(MigrationRestore *state)
{
    REG *r = &state->registers;
    for (unsigned i = 0; i < state->frame_count; i++)
    {
        RestoreFrame *saved = &state->frames[i];
        size_t header = offsetof(Stkext, reg.tos.fu);
        Stkext *extent = calloc(1, header + saved->region.size);
        if (!extent)
        {
            return 0;
        }
        extent->reg.TR = saved->type;
        extent->reg.EX = r->EX;
        extent->reg.SP = r->SP;
        extent->reg.TS = r->TS;
        Frame *frame = extent->reg.tos.fr;
        frame->fp = r->FP;
        frame->lr = r->PC;
        initmem(saved->type, frame);
        r->FP = (uchar *)frame;
        r->SP = r->FP + saved->region.size;
        r->TS = r->SP;
        r->EX = extent->stack;
        r->PC = state->module->prog + saved->pc;
        saved->region.data = r->FP;
        saved->region.type = saved->type;
        saved->region.start = sizeof(*frame);
    }
    return 1;
}


/* EN: Rebind an approved native library through the loaded image's import table.
 * RU: Привязать разрешённую нативную библиотеку через таблицу импортов образа. */
static Modlink *bind_sys(Module *owner, uint32_t ordinal)
{
    if (!owner->ldt)
    {
        return H;
    }
    for (uint32_t i = 0; i <= ordinal; i++)
    {
        if (!owner->ldt[i])
        {
            return H;
        }
    }
    Module *sys = lookmod("$Sys");
    return sys ? linkmod(sys, owner->ldt[ordinal], 0) : H;
}


/* EN: Allocate an object with its local descriptor; graph edges attach only after validation.
 * RU: Выделить объект с локальным дескриптором и добавить связи лишь после проверки. */
static int allocate_object(MigrationRestore *state, RestoreObject *object)
{
    RestoreRegion *region = &object->region;
    Type *type;
    switch (object->kind)
    {
    case MigrationString:
    case MigrationRunes:
    {
        int wide = object->kind == MigrationRunes;
        unsigned width = wide ? sizeof(Rune) : 1;
        if (object->count || object->descriptor || region->count ||
            region->size > INT_MAX || region->size % width || (wide && !region->size))
        {
            return 0;
        }
        String *string = wide ? newrunes((int)(region->size / width)) : newstring((int)region->size);
        object->value = string;
        region->data = (uchar *)string->Sascii;
        break;
    }
    case MigrationRecord:
        type = type_at(state->module, object->descriptor, 0);
        if (!type || type->size < 0 || object->count || region->size != (uint32_t)type->size)
        {
            return 0;
        }
        object->value = H2D(void *, heapz(type));
        region->type = type;
        region->data = object->value;
        break;
    case MigrationArray:
    {
        type = type_at(state->module, object->descriptor, 1);
        if (!type || type->size <= 0 || object->count > INT_MAX ||
            (uint64_t)object->count * (unsigned)type->size != region->size)
        {
            return 0;
        }
        Array *array = H2D(Array *, heaparray(type, (int)object->count));
        object->value = array;
        region->type = type;
        region->data = array->data;
        break;
    }
    case MigrationSys:
        if (object->count || region->size || region->count)
        {
            return 0;
        }
        object->value = bind_sys(state->module, object->descriptor);
        if (object->value == H)
        {
            return 0;
        }
        break;
    default:
        return 0;
    }
    object->rooted = dvm_runtime_root_add(D2H(object->value));
    return object->rooted;
}


/* EN: Link the image without dispatching entry and hold all staged objects across native waits.
 * RU: Связать образ без вызова entry и удержать объекты во время нативных ожиданий. */
static int build_state(MigrationRestore *state)
{
    Import empty = {0};
    dvm_runtime_module_retain(&state->module->ref);
    state->link = linkmod(state->module, &empty, 1);
    if (state->link == H || !(state->link_rooted = dvm_runtime_root_add(D2H(state->link))))
    {
        return 0;
    }
    state->registers.M = state->link;
    state->registers.MP = state->link->MP;
    if (state->link->MP != H)
    {
        state->mp.data = state->link->MP;
        state->mp.type = D2H(state->mp.data)->t;
    }
    if (state->mp.size != (state->mp.type ? (uint32_t)state->mp.type->size : 0) ||
        !allocate_stack(state))
    {
        return 0;
    }
    for (uint32_t i = 0; i < state->object_count; i++)
    {
        if (!allocate_object(state, &state->objects[i]))
        {
            return 0;
        }
    }
    return dvm_migration_restore_regions(state);
}


/* EN/RU: See state.h. / См. state.h. */
MigrationRestore *dvm_migration_prepare(const char *label, const unsigned char *bytes, size_t size)
{
    MigrationRestore *state = calloc(1, sizeof(*state));
    if (!state)
    {
        return NULL;
    }
    if (waserror())
    {
        dvm_migration_release(state);
        nexterror();
    }
    if (!read_state(state, label, (MigrationRead){bytes, size}) || !build_state(state))
    {
        dvm_migration_release(state);
        state = NULL;
    }
    poperror();
    return state;
}


/* EN/RU: See state.h. / См. state.h. */
DVM_Provider *dvm_migration_image(const MigrationRestore *state)
{
    return state ? dvm_module_adapter(state->image, state->image_size) : NULL;
}


/* EN/RU: See state.h. / См. state.h. */
int dvm_migration_resume(MigrationRestore *state, DVM_LaunchHandoff *handoff,
    const DVM_LaunchCompletion *completion)
{
    if (!state || state->published)
    {
        return 0;
    }
    handoff->migration_first = 1;
    handoff->arguments = NULL;
    handoff->description.argument_bytes = 0;
    if (!dvm_runtime_create_hosted_child(state->link, &state->registers, handoff, completion))
    {
        return 0;
    }
    state->published = 1;
    return 1;
}


/* EN/RU: See state.h. / См. state.h. */
void dvm_migration_release(MigrationRestore *state)
{
    if (!state)
    {
        return;
    }
    if (!state->published)
    {
        /* Break the graph while all allocated nodes still have private roots.
         * Разорвать связи, пока выделенные узлы ещё удерживаются корнями. */
        for (uint32_t i = 0; i < state->object_count; i++)
        {
            dvm_migration_discard_region(state->objects[i].region);
        }
        dvm_migration_discard_region(state->mp);
        for (unsigned i = 0; i < state->frame_count; i++)
        {
            dvm_migration_discard_region(state->frames[i].region);
        }
        uchar *extent = state->registers.EX;
        while (extent)
        {
            Stkext *stack = (Stkext *)extent;
            extent = stack->reg.EX;
            free(stack);
        }
    }
    for (uint32_t i = 0; i < state->object_count; i++)
    {
        RestoreObject *object = &state->objects[i];
        if (object->rooted)
        {
            dvm_runtime_root_remove(D2H(object->value));
        }
        if (object->value && object->value != H)
        {
            destroy(object->value);
        }
    }
    if (state->link_rooted)
    {
        dvm_runtime_root_remove(D2H(state->link));
    }
    if (state->link && state->link != H)
    {
        destroy(state->link);
    }
    if (state->module)
    {
        unload(state->module);
    }
    free(state->objects);
    free(state);
}
