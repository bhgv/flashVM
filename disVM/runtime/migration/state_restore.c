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
#include "runt.h"
#include "module_counts.h"
#include "heap_counts.h"
#include "root_registry.h"
#include "vfs/launch/runtime.h"
#include "vfs/module_adapter.h"
#include "state_restore.h"
#include "activation.h"
#include "grants.h"
#include "launch_files.h"
#include "channel_grants.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* EN: Resolve an exact image type or a fixed scalar array element type.
 * RU: Разрешить точный тип образа или встроенный тип элемента массива. */
/* EN: Resolve typed values without borrowing an address supplied by the source.
 * RU: Разрешить типы без разыменования адресов источника. */
static Type *type_at(MigrationRestore *state, const RestoreObject *object, int elements)
{
    Module *module = state->graph ?
        (object->scope < state->image_count ? state->images[object->scope].module : NULL) : state->module;
    uint32_t ordinal = object->descriptor;
    if (module && ordinal < (uint32_t)module->ntype)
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
        type = type_at(state, object, 0);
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
        type = type_at(state, object, 1);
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
    case MigrationChannel:
        object->value = dvm_migration_restore_channel(state, object);
        if (!object->value || object->value == H)
        {
            return 0;
        }
        break;
    case MigrationArrayView:
        object->value = dvm_migration_restore_view(state, object);
        if (!object->value || object->value == H)
        {
            return 0;
        }
        break;
    case MigrationDescriptor:
        object->value = dvm_migration_restore_fd(object);
        if (!object->value || object->value == H)
        {
            return 0;
        }
        break;
    case MigrationVfsRoot:
        object->value = state->graph ? dvm_migration_restore_grant(object) : H;
        if (object->value == H)
        {
            return 0;
        }
        break;
    case MigrationChannelProxy:
        object->value = state->graph ? dvm_migration_restore_proxy(object) : H;
        if (object->value == H)
        {
            return 0;
        }
        break;
    case MigrationModuleLink:
    case MigrationNativeLink:
    case MigrationRemoteLink:
        if (!state->graph || (object->kind == MigrationModuleLink && object->descriptor != UINT32_MAX &&
            object->descriptor >= state->object_count))
        {
            return 0;
        }
        object->value = dvm_migration_restore_binding(state, object);
        if (!object->value || object->value == H)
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
static int build_legacy_link(MigrationRestore *state)
{
    Import empty = {0};
    dvm_runtime_module_retain(&state->module->ref);
    state->link = linkmod(state->module, &empty, 1);
    if (state->link == H || !(state->link_rooted = dvm_runtime_root_add(D2H(state->link))))
    {
        return 0;
    }
    state->residents[0].registers.M = state->link;
    state->residents[0].registers.MP = state->link->MP;
    if (state->link->MP != H)
    {
        state->mp.data = state->link->MP;
        state->mp.type = D2H(state->mp.data)->t;
    }
    return state->mp.size == (state->mp.type ? (uint32_t)state->mp.type->size : 0);
}


/* EN: Attach module data only after every graph identity exists.
 * RU: Подключить данные модулей после создания всех узлов графа. */
static int attach_module_data(MigrationRestore *state)
{
    for (uint32_t i = 0; i < state->object_count; i++)
    {
        RestoreObject *object = &state->objects[i];
        if (object->kind != MigrationModuleLink || object->descriptor == UINT32_MAX)
        {
            continue;
        }
        RestoreObject *data = &state->objects[object->descriptor];
        Modlink *link = object->value;
        if (!link->m->origmp || data->kind != MigrationRecord ||
            D2H(data->value)->t != D2H(link->m->origmp)->t)
        {
            return 0;
        }
        Heap *heap = D2H(data->value);
        dvm_runtime_heap_retain(&heap->ref);
        Setmark(heap);
        link->MP = data->value;
    }
    return 1;
}


/* EN: Allocate module and heap identities before attaching any guest strong edge.
 * RU: Создать экземпляры модулей и объекты до установки сильных связей гостя. */
static int build_state(MigrationRestore *state)
{
    if (!state->graph && !build_legacy_link(state))
    {
        return 0;
    }
    for (uint32_t i = 0; i < state->object_count; i++)
    {
        if (state->objects[i].kind != MigrationArrayView && !allocate_object(state, &state->objects[i]))
        {
            return 0;
        }
    }
    for (uint32_t i = 0; i < state->object_count; i++)
    {
        RestoreObject *object = &state->objects[i];
        if ((object->kind == MigrationArrayView && !allocate_object(state, object)) ||
            (object->kind == MigrationChannel && !dvm_migration_attach_channel(state, object)))
        {
            return 0;
        }
    }
    if (!attach_module_data(state))
    {
        return 0;
    }
    for (uint32_t i = 0; i < state->resident_count; i++)
    {
        if (!dvm_migration_allocate_stack(state, &state->residents[i]))
        {
            return 0;
        }
    }
    return dvm_migration_restore_regions(state);
}


/* EN/RU: See state.h. / См. state.h. */
MigrationRestore *dvm_migration_prepare(const char *label, const unsigned char *bytes, size_t size,
    DVM_Namespace *libraries)
{
    MigrationRestore *state = calloc(1, sizeof(*state));
    if (!state)
    {
        return NULL;
    }
    state->libraries = libraries;
    if (waserror())
    {
        dvm_migration_release(state);
        nexterror();
    }
    if (!dvm_migration_read_state(state, label, (MigrationRead){bytes, size}) || !build_state(state))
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
    handoff->migration_script_scope = state->script_scope;
    handoff->arguments = NULL;
    handoff->description.argument_bytes = 0;
    return dvm_migration_activate(state, handoff, completion);
}


/* EN/RU: See state.h. / См. state.h. */
void dvm_migration_release(MigrationRestore *state)
{
    if (!state)
    {
        return;
    }
#ifdef DVM_TERMINAL_LAUNCH
    dvm_paired_ui_discard(state->ui);
#endif
    if (!state->published)
    {
        /* Break the graph while all allocated nodes still have private roots.
         * Разорвать связи, пока выделенные узлы ещё удерживаются корнями. */
        for (uint32_t i = 0; i < state->object_count; i++)
        {
            dvm_migration_discard_region(state->objects[i].region);
        }
        dvm_migration_discard_region(state->mp);
        for (uint32_t i = 0; i < state->object_count; i++)
        {
            RestoreObject *object = &state->objects[i];
            if (object->kind == MigrationChannel && object->value && object->value != H)
            {
                Channel *channel = object->value;
                if (channel->buf != H)
                {
                    destroy(channel->buf);
                    channel->buf = H;
                }
            }
            if (object->kind == MigrationModuleLink && object->value && object->value != H)
            {
                Modlink *link = object->value;
                if (link->MP != H)
                {
                    destroy(link->MP);
                    link->MP = H;
                }
            }
        }
    }
    for (uint32_t r = 0; r < state->resident_count; r++)
    {
        RestoreResident *resident = &state->residents[r];
        if (!resident->published)
        {
            for (uint32_t i = 0; i < resident->frame_count; i++)
            {
                dvm_migration_discard_region(resident->frames[i].region);
            }
            dvm_migration_free_stack(resident);
        }
        free(resident->frames);
        dvm_launch_files_release(resident->files);
    }
    free(state->residents);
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
    if (!state->graph && state->link && state->link != H)
    {
        destroy(state->link);
    }
    if (!state->graph && state->module)
    {
        unload(state->module);
    }
    for (uint32_t i = 0; i < state->image_count; i++)
    {
        if (state->images[i].module)
        {
            unload(state->images[i].module);
        }
    }
    free(state->images);
    free(state->objects);
    free(state);
}
