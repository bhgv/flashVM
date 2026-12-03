/* Copyright (c) 2026 bhgv
 * EN: Open SQLite database and sidecars relative to a retained Linux directory.
 * RU: Открывать базу SQLite и её служебные файлы от закреплённого каталога Linux.
 */
#include "sqlite_volume.h"
#include "linux/anchor_fd.h"
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static sqlite3_vfs anchored_vfs; /* Unix SQLite operations with the retained pathname intact. */
static pthread_once_t initialized = PTHREAD_ONCE_INIT; /* Process lifetime registration. */


/* EN: Copy our generated path verbatim. Resolving /proc/self/fd back to the
 * directory's former pathname would discard its capability before SQLite opens sidecars.
 * RU: Скопировать созданный путь буквально. Разрешение /proc/self/fd в старое
 * имя каталога потеряло бы закрепление при открытии служебных файлов SQLite. */
static int full_path(sqlite3_vfs *vfs, const char *path, int capacity, char *out)
{
    (void)vfs;
    size_t length = strlen(path) + 1;
    if (capacity <= 0 || length > (size_t)capacity)
    {
        return SQLITE_CANTOPEN;
    }
    memcpy(out, path, length);
    return SQLITE_OK;
}


/* EN: Register an independent Unix VFS name once; retain normal SQLite inode locks,
 * journaling and final-component O_NOFOLLOW for databases and sidecars.
 * RU: Зарегистрировать отдельное имя Unix VFS; сохранить штатные блокировки SQLite,
 * журнал и O_NOFOLLOW последнего компонента базы и служебных файлов. */
static void register_anchor_vfs(void)
{
    sqlite3_vfs *base = sqlite3_vfs_find("unix");
    if (base)
    {
        anchored_vfs = *base;
        anchored_vfs.pNext = NULL;
        anchored_vfs.zName = "disvm-anchor";
        anchored_vfs.xFullPathname = full_path;
        if (sqlite3_vfs_register(&anchored_vfs, 0) != SQLITE_OK)
        {
            anchored_vfs.zName = NULL;
        }
    }
}


/* EN: Resolve one leaf using a borrowed pinned parent. On success the provider
 * retains that parent across all database and journal I/O. Return a static error on failure.
 * RU: Открыть один файл в заимствованном закреплённом каталоге. При успехе
 * провайдер удержит каталог для базы и журнала. При отказе вернуть статическую ошибку. */
DVM_Provider *dvm_volume_sqlite_at(DVM_Anchor *parent, const char *name, int writable, const char **error)
{
    char path[DVM_NS_PATH_LIMIT];
    struct stat status;
    int descriptor = fvm_port_linux_anchor_fd(dvm_anchor_port(parent));
    *error = "invalid SQLite database path";
    if (descriptor < 0 || !*name || strchr(name, '/') || !strcmp(name, ".") || !strcmp(name, ".."))
    {
        return NULL;
    }
    int length = snprintf(path, sizeof(path), "/proc/self/fd/%d/%s", descriptor, name);
    if (length < 0 || (size_t)length >= sizeof(path) ||
        (lstat(path, &status) == 0 ? !S_ISREG(status.st_mode) : errno != ENOENT || !writable))
    {
        return NULL;
    }
    *error = "cannot initialize anchored SQLite filesystem";
    if (pthread_once(&initialized, register_anchor_vfs) || !anchored_vfs.zName)
    {
        return NULL;
    }
    return dvm_sqlite_open_volume(path, anchored_vfs.zName, parent, writable, 0, error);
}
