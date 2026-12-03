/* Copyright (c) 2026 bhgv
 * EN: Mount file-backed volumes using only the calling Dis namespace's capabilities.
 * RU: Монтировать файловые тома через права пространства имён вызывающего Dis.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "runt.h"
#include "sys_capture.h"
#include "runtime_gc.h"
#include "raise.h"
#include "kernel.h"
#include "vfsnative_decl.h"
#include "vfs/cancel.h"
#include "vfs/guest.h"
#include "vfs/path_cancel.h"
#include "vfs/native_wait.h"
#include "volume.h"
#include <string.h>

extern char *dvm_runtime_file_path(String *name); /* Validated UTF-8 while the caller frame is rooted. */

enum
{
    MountArchive = 0, /* Read-only archive, possibly already inside another mount. */
    MountSqlite = 1, /* Native database with its own journal and writable content. */
    MountSqliteReadOnly = 2 /* Read-only filesystem database or SQLar. */
};


/* EN: Copy a borrowed guest path before releasing VM admission.
 * RU: Скопировать заимствованный путь гостя перед выходом из области доступа к VM. */
static int copy_path(String *input, char out[DVM_NS_PATH_LIMIT])
{
    const char *path = dvm_runtime_file_path(input);
    if (!path || !*path || strlen(path) >= DVM_NS_PATH_LIMIT)
    {
        return 0;
    }
    strcpy(out, path);
    return 1;
}


/* EN: Open the already selected source and transfer its seekable file to libarchive.
 * RU: Открыть уже выбранный источник и передать его файл с seek драйверу libarchive. */
static DVM_Provider *mount_archive(DVM_ResourcePlan *source, const char **error)
{
    DVM_VfsHandle image = {0};
    FVM_PortFile *file = NULL;
    FVM_PortDirectory *directory = NULL;
    *error = "cannot read archive source";
    if (source->provider)
    {
        if (dvm_provider_open(source->provider, source->relative, "r", &image) != FVM_OK)
        {
            return NULL;
        }
    }
    else if (dvm_resource_open(source, "r", &file, &directory) != FVM_OK || !file ||
        !dvm_vfs_adopt(&image, file, NULL))
    {
        fvm_port_file_close(file);
        fvm_port_directory_close(directory);
        return NULL;
    }
    return dvm_volume_archive_handle(&image, 0, error);
}


/* EN: Resolve the selected database's parent from its retained native anchor.
 * The SQLite handle owns a separate parent pin through journal and database close.
 * RU: Найти родителя выбранной базы от удерживаемого нативного каталога.
 * Дескриптор SQLite держит отдельную ссылку до закрытия базы и журнала. */
static DVM_Provider *mount_database(DVM_ResourcePlan *source, int writable, const char **error)
{
    *error = "SQLite requires a native file in the current namespace";
    if (source->provider)
    {
        if (writable)
        {
            return NULL;
        }
        DVM_VfsHandle image = {0};
        *error = "cannot read SQLite image";
        if (dvm_provider_open(source->provider, source->relative, "r", &image) != FVM_OK)
        {
            return NULL;
        }
        return dvm_volume_sqlite_image(&image, error);
    }
    if (!source->anchor)
    {
        return NULL;
    }
    const char *slash = strrchr(source->relative, '/');
    char path[DVM_NS_PATH_LIMIT] = ".";
    if (slash)
    {
        size_t length = (size_t)(slash - source->relative);
        memcpy(path, source->relative, length);
        path[length] = '\0';
    }
    DVM_Anchor *parent = dvm_anchor_open(source->anchor, path);
    if (!parent)
    {
        *error = "cannot open SQLite parent directory";
        return NULL;
    }
    DVM_Provider *provider = dvm_volume_sqlite_at(parent, slash ? slash + 1 : source->relative, writable, error);
    dvm_anchor_release(parent);
    return provider;
}


/* EN: Open a source from the frozen selection, then install into the same group revision.
 * Return 1 on commit, 0 on stale revision and -1 on failure. Native I/O may block.
 * RU: Открыть закреплённый источник и смонтировать с той же ревизией группы.
 * Вернуть 1 при успехе, 0 при старой ревизии и -1 при отказе. Нативный ввод-вывод может ждать. */
static int mount_selected(DVM_ResourcePlan *source, const DVM_NamespacePlan *target, WORD kind, const char **error)
{
    int writable = kind == MountSqlite;
    source->requested_access = writable ? FVM_ACCESS_READ | FVM_ACCESS_WRITE : FVM_ACCESS_READ;
    if (dvm_union_select(source, writable) != FVM_OK)
    {
        *error = "cannot resolve volume source";
        return -1;
    }
    DVM_Provider *provider = kind == MountArchive ? mount_archive(source, error) :
        mount_database(source, writable, error);
    if (!provider)
    {
        return -1;
    }
    int result = -1;
    *error = "cannot install filesystem in the current namespace";
    if (!dvm_cancel_requested(dvm_cancel_current()))
    {
        result = writable ? dvm_namespace_mount_provider_create(source->group, target, provider, source->names.path) :
            dvm_namespace_mount_provider(source->group, target, provider, source->names.path);
    }
    dvm_provider_release(provider);
    return result;
}


/* EN: Snapshot guest arguments and mount their selected file outside VM admission.
 * Return zero on success or -1 and %r on failure. Never reopen a display pathname.
 * RU: Скопировать аргументы и смонтировать выбранный файл вне области доступа к VM.
 * Вернуть ноль при успехе либо -1 и ошибку в %r. Не переоткрывать диагностический путь. */
void Vfsnative_mountvolume(void *frame)
{
    F_Vfsnative_mountvolume call;
    char from[DVM_NS_PATH_LIMIT], on[DVM_NS_PATH_LIMIT];
    const char *error = "invalid volume source, target or kind";
    WORD result = -1;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Vfsnative_mountvolume, ret), sizeof(*call.ret));
    DVM_Namespace *group = dvm_namespace_current_group();
    DVM_ResourcePlan source;
    DVM_NamespacePlan target;
    if (call.kind >= MountArchive && call.kind <= MountSqliteReadOnly &&
        copy_path(call.source, from) && copy_path(call.target, on) && dvm_resource_plan(group, from, 0, &source))
    {
        error = "namespace changed before mount";
        if (dvm_namespace_plan(group, on, &target) && source.names.version == target.version)
        {
            DVM_VfsWait *wait = NULL;
            int released = dvm_path_cancellable(&source) ?
                dvm_vfs_path_enter(&wait) : dvm_runtime_gc_native_try_leave();
            if (released >= 0)
            {
                int mounted = mount_selected(&source, &target, call.kind, &error);
                int cancelled = dvm_vfs_wait_end(wait);
                dvm_runtime_gc_native_enter(released);
                if (mounted == 1)
                {
                    result = 0;
                }
                else if (cancelled)
                {
                    error = "volume mount cancelled";
                }
                else if (!mounted)
                {
                    error = "namespace changed before mount";
                }
            }
            else
            {
                error = "volume mount cancelled or unavailable";
            }
        }
        dvm_resource_close(&source);
    }
    if (result < 0)
    {
        kwerrstr("%s", error);
    }
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}
