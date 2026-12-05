/* Copyright (c) 2026 bhgv
 * EN: Rebind Dis FD graph nodes to the scoped Styx launch's already open handles.
 * RU: Привязать узлы FD к уже открытым дескрипторам контекстного запуска Styx.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "runt.h"
#include "runqueue.h"
#include "launch_files_internal.h"
#include "vfs/export.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "state_source.h"
#include "state_restore.h"
#include "grants.h"
#include "channel_grants.h"
#include <inttypes.h>
#include <stdio.h>
#ifdef DVM_TERMINAL_LAUNCH
#include "runtime_gc.h"
#include "vfs/native_wait.h"
#endif

extern Type *TFD; /* Registered builtin Sys.FD descriptor with a native suffix. */


/* EN/RU: Compare exact builtin descriptor identity. / Сравнить точный дескриптор builtin. */
int dvm_migration_source_is_fd(const Type *type)
{
    return TFD && type == TFD;
}


/* EN: Find an exact native slot and access in a borrowed descriptor table.
 * RU: Найти точный нативный слот и права в заимствованной таблице. */
static unsigned source_access(DVM_LaunchFiles *files, unsigned number, int actual, int ordinary)
{
    unsigned access = 0;
    int slot = dvm_launch_file_lookup(files, number, &access, 1);
    if (slot < 0 && !dvm_launch_file_is_hidden(files, number))
    {
        if (number <= 2 && ordinary)
        {
            slot = (int)number;
            access = number == 0 ? FVM_ACCESS_READ : FVM_ACCESS_WRITE;
        }
        else if (dvm_launch_pin_guest_file(files, number, &access, 1) == 1)
        {
            slot = (int)number;
            dvm_file_slots_drop_launch(slot);
        }
    }
    return slot == actual ? access : 0;
}


/* EN: Locate the exact wrapper even if another member of the job holds it in a shared object.
 * RU: Найти точную оболочку, даже если другой участник хранит её в общем объекте. */
int dvm_migration_source_fd(const Capture *capture, SourceObject *object, const void *value)
{
    const DVM_SysFD *fd = value;
    WORD number = fd->public_fd.fd;
    if (number < 0 || number >= DVM_LAUNCH_FD_COUNT)
    {
        return 0;
    }
    int actual = fd->launch_slot ? fd->launch_slot : (int)number;
    for (size_t i = 0; i < capture->member_count; i++)
    {
        SourceMember *member = &capture->members[i];
        if (member->file_owner != i)
        {
            continue;
        }
        const DVM_RuntimeProcess *owner = (const DVM_RuntimeProcess *)member->target->process;
        unsigned access = source_access(owner->launch_files, (unsigned)number, actual, !fd->launch_slot);
        if (access)
        {
            object->kind = MigrationDescriptor;
            object->scope = capture->file_tables ? (uint32_t)i : (uint32_t)capture->members[0].target->pid;
            object->descriptor = (uint32_t)number;
            object->count = access;
            if (access & DVM_FD_MIGRATION_PRIVATE)
            {
                member->private_files |= UINT32_C(1) << (unsigned)number;
            }
            return 1;
        }
    }
    return 0;
}


/* EN: Create the GC-owned Sys.FD shell without any native handle or close obligation.
 * RU: Создать оболочку Sys.FD без нативного дескриптора и обязанности закрытия. */
void *dvm_migration_restore_fd(const RestoreObject *object)
{
    if (!TFD || object->descriptor >= DVM_LAUNCH_FD_COUNT ||
        !(object->count & (FVM_ACCESS_READ | FVM_ACCESS_WRITE)) ||
        (object->count & ~(FVM_ACCESS_READ | FVM_ACCESS_WRITE | DVM_FD_MIGRATION_PRIVATE)) ||
        object->region.size || object->region.count)
    {
        return H;
    }
    DVM_SysFD *fd = H2D(DVM_SysFD *, heapz(TFD));
    fd->public_fd.fd = -1;
    return fd;
}


#ifdef DVM_TERMINAL_LAUNCH
/* EN: Prepare the presentation lease from the approved original-caller view outside admission.
 * RU: Подготовить предъявление из присланного вида исходного клиента вне допуска к куче. */
static int bind_presentation(MigrationRestore *state, DVM_LaunchHandoff *handoff, int original)
{
    DVM_VfsWait *wait;
    int released = original && handoff->program &&
        state->objects[state->ui_input].kind == MigrationChannel &&
        state->objects[state->ui_output].kind == MigrationChannel ? dvm_vfs_path_enter(&wait) : -1;
    if (released < 0)
    {
        return 0;
    }
    state->ui = dvm_paired_ui_prepare(handoff->program, state->ui_document, state->ui_fresh);
    if (dvm_vfs_wait_end(wait))
    {
        dvm_paired_ui_discard(state->ui);
        state->ui = NULL;
    }
    dvm_runtime_gc_native_enter(released);
    return state->ui != NULL;
}
#endif


/* EN: Open only the selected numbered view from the exact reverse caller grant.
 * RU: Открыть только выбранную номерную таблицу из точной встречной выдачи. */
static int open_table(DVM_LaunchHandoff *handoff, RestoreResident *resident, uint32_t index)
{
    char path[sizeof(".cap/fd-4294967295")];
    snprintf(path, sizeof(path), ".cap/fd-%" PRIu32, index);
    DVM_Provider *root = dvm_provider_capture(handoff->program, path);
    DVM_LaunchHandoff view = {.program = root, .program_var = handoff->program_var,
        .program_hidden_fds = resident->hidden_files};
    int ok = root && dvm_launch_files_open(&view, &resident->files) && resident->files;
    dvm_provider_release(root);
    if (ok)
    {
        dvm_launch_files_reserve_numbers(resident->files, resident->reserved_files);
    }
    return ok;
}


/* EN: Consume the caller's existing export once, then pin each alias to the same retained cursor.
 * RU: Один раз принять существующую выдачу клиента и закрепить ссылки на ту же позицию файла. */
int dvm_migration_bind_resources(MigrationRestore *state, DVM_LaunchHandoff *handoff, int original)
{
    for (uint32_t i = 0; i < state->object_count; i++)
    {
        const RestoreObject *object = &state->objects[i];
        if (object->kind == MigrationDescriptor && state->file_tables)
        {
            if (!original || object->scope >= state->resident_count ||
                state->residents[object->scope].file_owner != object->scope)
            {
                return 0;
            }
        }
        else if ((object->kind == MigrationDescriptor || object->kind == MigrationVfsRoot ||
            object->kind == MigrationChannelProxy) &&
            (!original || object->scope != handoff->program_pid))
        {
            return 0;
        }
    }
    DVM_LaunchFiles *files = NULL;
    if (state->file_tables)
    {
        if (!original || !handoff->program)
        {
            return 0;
        }
        for (uint32_t i = 0; i < state->resident_count; i++)
        {
            RestoreResident *resident = &state->residents[i];
            if (resident->file_owner == i && !open_table(handoff, resident, i))
            {
                return 0;
            }
        }
        files = state->residents[0].files;
        if (!dvm_launch_files_retain(files))
        {
            return 0;
        }
        handoff->reserved_fds = state->residents[0].reserved_files;
    }
    else if (!dvm_launch_files_open(handoff, &files) || (!files && !(files = dvm_launch_files_create())))
    {
        return 0;
    }
    handoff->prepared_files = files;
    handoff->release_prepared_files = dvm_launch_files_release;
    for (uint32_t i = 0; i < state->object_count; i++)
    {
        const RestoreObject *object = &state->objects[i];
        if (object->kind == MigrationDescriptor)
        {
            DVM_LaunchFiles *selected = state->file_tables ? state->residents[object->scope].files : files;
            unsigned access;
            int slot = dvm_launch_file_lookup(selected, object->descriptor, &access, 1);
            unsigned required = object->count & FVM_ACCESS_MASK;
            if (slot < 0 || (access & required) != required || !dvm_file_slots_retain_launch(slot))
            {
                return 0;
            }
            DVM_SysFD *fd = object->value;
            fd->public_fd.fd = object->descriptor;
            fd->launch_slot = slot;
            if (object->count & DVM_FD_MIGRATION_PRIVATE)
            {
                dvm_launch_file_migration_private(selected, object->descriptor);
            }
        }
        else if (object->kind == MigrationVfsRoot && !dvm_migration_attach_grant(object, handoff->program))
        {
            return 0;
        }
        else if (object->kind == MigrationChannelProxy && !dvm_migration_attach_proxy(state, i, handoff->program))
        {
            return 0;
        }
    }
#ifdef DVM_TERMINAL_LAUNCH
    if (state->paired)
    {
        return bind_presentation(state, handoff, original);
    }
#endif
    return 1;
}
