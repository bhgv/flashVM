/* Copyright (c) 2026 bhgv
 * EN: Stage and reattach exact VFS capability roots over the original native caller context.
 * RU: Подготовить и подключить точные корни полномочий VFS исходного клиента.
 */
#include "vfs/cap_internal.h"
#include "vfs/native_wait.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "launch_files.h"
#include "runqueue.h"
#include "file_slots.h"
#include "state_source.h"
#include "state_restore.h"
#include "channel_grants.h"
#ifdef DVM_TERMINAL_LAUNCH
#include "terminal_launch/paired_relay.h"
#endif
#include <inttypes.h>
#include <stdio.h>


/* EN/RU: See grants.h. / См. grants.h. */
int dvm_migration_source_grant(const Capture *capture, SourceObject *object, const void *value)
{
    DVM_CapState *cap = dvm_cap_try_root((void *)value);
    if (!cap || !cap->root || !(dvm_provider_native_flags(cap->root) & DVM_PROVIDER_CANCEL_PATH))
    {
        return 0;
    }
    object->kind = MigrationVfsRoot;
    object->scope = (uint32_t)capture->members[0].target->pid;
    object->descriptor = (uint32_t)capture->count;
    object->count = dvm_cap_is_integer(cap);
    object->grant = cap->root;
    return 1;
}


/* EN: Consume the projection on the existing native close worker.
 * RU: Освободить проекцию в штатном потоке закрытия. */
static void release_projection(void *state)
{
    dvm_provider_release(state);
}


/* EN: Export the canonical native descriptor view, including an empty one.
 * RU: Выдать каноническую нативную таблицу дескрипторов, включая пустую. */
static int project_files(DVM_View *view, const SourceMember *member)
{
    const DVM_RuntimeProcess *owner = (const DVM_RuntimeProcess *)member->target->process;
    int ready;
    DVM_Provider *fds = dvm_launch_fd_view_with_base(owner->launch_files, NULL, &ready, member->private_files);
    DVM_View *directory = ready ? dvm_view_create(NULL, NULL, NULL) : NULL;
    if (directory && fds && !dvm_view_map(directory, "/.fd", fds, ".", FVM_ACCESS_MASK, DVM_VIEW_TREE))
    {
        dvm_view_discard(directory);
        directory = NULL;
    }
    dvm_provider_release(fds);
    DVM_Provider *root = dvm_view_freeze(directory);
    char path[sizeof("/fd-4294967295")];
    snprintf(path, sizeof(path), "/fd-%" PRIu32, member->file_owner);
    int mapped = root && dvm_view_map(view, path, root, ".", FVM_ACCESS_MASK, DVM_VIEW_TREE);
    dvm_provider_release(root);
    return mapped;
}


/* EN/RU: See grants.h. Source roots stay live until after the private projection is pinned.
 * См. grants.h. Исходные корни живы до удержания приватной проекции. */
int dvm_migration_grants_capture(const Capture *capture, MigrationGrants *out)
{
    DVM_View *view = NULL;
#ifdef DVM_TERMINAL_LAUNCH
    if (capture->ui_provider)
    {
        view = dvm_view_create(NULL, NULL, NULL);
        if (!view || !dvm_view_map(view, "/" DVM_PAIRED_RELAY_NODE, capture->ui_provider, ".",
            FVM_ACCESS_MASK, DVM_VIEW_TREE))
        {
            dvm_view_discard(view);
            return 0;
        }
    }
#endif
    if (capture->file_tables)
    {
        if (!view)
        {
            view = dvm_view_create(NULL, NULL, NULL);
        }
        for (size_t i = 0; i < capture->member_count; i++)
        {
            if (!view || (capture->members[i].file_owner == i && !project_files(view, &capture->members[i])))
            {
                dvm_view_discard(view);
                return 0;
            }
        }
    }
    uint32_t private_files = capture->members[0].private_files;
    for (size_t i = 0; i < capture->count; i++)
    {
        const SourceObject *object = &capture->objects[i];
        if (object->kind == MigrationChannelProxy && object->count == i)
        {
            if (!view)
            {
                view = dvm_view_create(NULL, NULL, NULL);
            }
            if (!view || !dvm_migration_project_proxy(view, object))
            {
                dvm_view_discard(view);
                return 0;
            }
        }
        else if (object->grant && object->kind != MigrationChannelProxy)
        {
            if (!view)
            {
                view = dvm_view_create(NULL, NULL, NULL);
            }
            char path[sizeof("/4294967295")];
            snprintf(path, sizeof(path), "/%" PRIu32, object->descriptor);
            if (!view || !dvm_view_map(view, path, object->grant, ".", FVM_ACCESS_MASK, DVM_VIEW_TREE))
            {
                dvm_view_discard(view);
                return 0;
            }
        }
    }
    if (!view)
    {
        out->private_files = private_files;
        return 1;
    }
    DVM_CloseJob *retire = dvm_close_prepare();
    if (!retire)
    {
        dvm_view_discard(view);
        return 0;
    }
    DVM_Provider *root = dvm_view_freeze(view);
    if (!root)
    {
        dvm_close_discard(retire);
        return 0;
    }
    *out = (MigrationGrants){.root = root, .retire = retire, .private_files = private_files,
        .ui_relay = capture->ui_relay};
    return 1;
}


/* EN/RU: See grants.h. / См. grants.h. */
void dvm_migration_grants_clear(MigrationGrants *grants)
{
    static const DVM_VfsOps cleanup = {.close = release_projection};
    if (grants->root)
    {
        DVM_VfsHandle handle = {.ops = &cleanup, .state = grants->root, .native_flags = DVM_VFS_CANCEL_CLOSE};
        dvm_close_submit_resource(grants->retire, &handle);
    }
    *grants = (MigrationGrants){0};
}


/* EN/RU: See grants.h. The caller publishes the shell as a graph root immediately.
 * См. grants.h. Вызывающий сразу публикует оболочку как корень графа. */
void *dvm_migration_restore_grant(const RestoreObject *object)
{
    if (!object->scope || object->region.size || object->region.count || object->count > 1)
    {
        return H;
    }
    DVM_CapState *state;
    void *value = dvm_cap_new(DVM_CAP_ROOT, &state);
    if (state)
    {
        state->proxied_integer = object->count;
        ptrdel(D2H(value));
    }
    return value;
}


/* EN/RU: See grants.h. Only the exact per-cut directory is consulted.
 * См. grants.h. Используется только точный каталог данной остановки. */
int dvm_migration_attach_grant(const RestoreObject *object, DVM_Provider *program)
{
    DVM_CapState *state = dvm_cap_try_root(object->value);
    DVM_VfsWait *wait;
    int released = state && program ? dvm_vfs_path_enter(&wait) : -1;
    if (released < 0)
    {
        return 0;
    }
    char path[sizeof(".cap/4294967295")];
    snprintf(path, sizeof(path), ".cap/%" PRIu32, object->descriptor);
    DVM_Provider *root = dvm_provider_capture(program, path);
    int cancelled = dvm_vfs_wait_end(wait);
    if (cancelled || !(dvm_provider_native_flags(root) & DVM_PROVIDER_CANCEL_PATH))
    {
        dvm_provider_release(root);
        root = NULL;
    }
    state->root = root;
    dvm_runtime_gc_native_enter(released);
    return root != NULL;
}
