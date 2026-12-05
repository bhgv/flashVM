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
#include "launch_files.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "state_source.h"
#include "state_restore.h"
#include "grants.h"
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


/* EN: Resolve the source's exact wrapper through its published file number and verify alias identity.
 * RU: Разрешить точную оболочку по выданному номеру и проверить идентичность ссылки. */
int dvm_migration_source_fd(const Capture *capture, SourceObject *object, const void *value)
{
    const DVM_SysFD *fd = value;
    WORD number = fd->public_fd.fd;
    if (number < 0 || number >= DVM_LAUNCH_FD_COUNT)
    {
        return 0;
    }
    const DVM_RuntimeProcess *process = (const DVM_RuntimeProcess *)capture->target->process;
    unsigned access = 0;
    int slot = dvm_launch_file_lookup(process->launch_files, (unsigned)number, &access, 1);
    if (slot < 0 && !dvm_launch_file_is_hidden(process->launch_files, (unsigned)number))
    {
        if (number <= 2 && !fd->launch_slot)
        {
            slot = (int)number;
            access = number == 0 ? FVM_ACCESS_READ : FVM_ACCESS_WRITE;
        }
        else if (dvm_launch_pin_guest_file(process->launch_files, (unsigned)number, &access, 1) == 1)
        {
            slot = (int)number;
            dvm_file_slots_drop_launch(slot);
        }
    }
    int actual = fd->launch_slot ? fd->launch_slot : (int)number;
    if (!access || slot != actual)
    {
        return 0;
    }
    object->kind = MigrationDescriptor;
    object->scope = (uint32_t)capture->members[0].target->pid;
    object->descriptor = (uint32_t)number;
    object->count = access;
    return 1;
}


/* EN: Create the GC-owned Sys.FD shell without any native handle or close obligation.
 * RU: Создать оболочку Sys.FD без нативного дескриптора и обязанности закрытия. */
void *dvm_migration_restore_fd(const RestoreObject *object)
{
    if (!TFD || !object->scope || object->descriptor >= DVM_LAUNCH_FD_COUNT ||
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


/* EN: Consume the caller's existing export once, then pin each alias to the same retained cursor.
 * RU: Один раз принять существующую выдачу клиента и закрепить ссылки на ту же позицию файла. */
int dvm_migration_bind_resources(MigrationRestore *state, DVM_LaunchHandoff *handoff, int original)
{
    for (uint32_t i = 0; i < state->object_count; i++)
    {
        const RestoreObject *object = &state->objects[i];
        if ((object->kind == MigrationDescriptor || object->kind == MigrationVfsRoot) &&
            (!original || object->scope != handoff->program_pid))
        {
            return 0;
        }
    }
    DVM_LaunchFiles *files = NULL;
    if (!dvm_launch_files_open(handoff, &files) || (!files && !(files = dvm_launch_files_create())))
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
            unsigned access;
            int slot = dvm_launch_file_lookup(files, object->descriptor, &access, 1);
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
                dvm_launch_file_migration_private(files, object->descriptor);
            }
        }
        else if (object->kind == MigrationVfsRoot && !dvm_migration_attach_grant(object, handoff->program))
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
