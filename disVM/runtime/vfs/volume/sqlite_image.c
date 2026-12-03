/* Copyright (c) 2026 bhgv
 * EN: Expose a held, immutable SQLite image to SQLite's pager for read-only mounts.
 * RU: Предоставить закреплённый неизменяемый образ SQLite для чтения страниц.
 */
#include "sqlite_volume.h"
#include <limits.h>
#include <pthread.h>
#include <string.h>

typedef struct ImageFile
{
    sqlite3_file base; /* SQLite initializes the storage and owns close. */
    DVM_VfsHandle image; /* Owned seekable source for the open pager. */
    long length; /* Frozen extent of the image in bytes. */
} ImageFile;

static sqlite3_vfs image_vfs; /* One registered backend with standard Unix timing functions. */
static pthread_once_t image_once = PTHREAD_ONCE_INIT; /* Initialization on the first image mount. */
static __thread ImageFile *opening_image; /* Borrowed only during this native thread's sqlite3_open_v2. */


/* EN: Consume the held image; SQLite owns the file object itself.
 * RU: Освободить закреплённый образ; объект файла принадлежит SQLite. */
static int image_close(sqlite3_file *file)
{
    dvm_vfs_close(&((ImageFile *)file)->image);
    return SQLITE_OK;
}


/* EN: Read a byte range of the held image and implement SQLite's short-read result.
 * RU: Прочитать диапазон образа с соблюдением контракта короткого чтения SQLite. */
static int image_read(sqlite3_file *file, void *bytes, int count, sqlite3_int64 offset)
{
    ImageFile *image = (ImageFile *)file;
    long position;
    if (offset < 0 || count < 0 || dvm_volume_cancelled())
    {
        return SQLITE_IOERR_READ;
    }
    if (offset >= image->length)
    {
        memset(bytes, 0, (size_t)count);
        return SQLITE_IOERR_SHORT_READ;
    }
    if (dvm_vfs_seek(&image->image, (long)offset, FVM_FILE_SEEK_START, &position) != FVM_OK)
    {
        return SQLITE_IOERR_SEEK;
    }
    size_t available = (size_t)(image->length - (long)offset);
    size_t limit = available < (size_t)count ? available : (size_t)count;
    size_t copied = 0;
    while (copied < limit)
    {
        size_t received = 0;
        if (dvm_volume_cancelled() ||
            dvm_vfs_read(&image->image, (unsigned char *)bytes + copied, limit - copied, &received) != FVM_OK ||
            !received || received > limit - copied)
        {
            return SQLITE_IOERR_READ;
        }
        copied += received;
    }
    if (copied == (size_t)count)
    {
        return SQLITE_OK;
    }
    memset((unsigned char *)bytes + copied, 0, (size_t)count - copied);
    return SQLITE_IOERR_SHORT_READ;
}


/* EN: Copy the immutable extent to the borrowed pager output.
 * RU: Скопировать неизменяемый размер в буфер SQLite. */
static int image_size(sqlite3_file *file, sqlite3_int64 *size)
{
    *size = ((ImageFile *)file)->length;
    return SQLITE_OK;
}


/* EN: The prepared source is immutable; its pager needs no host lock or unlock.
 * RU: Подготовленный источник неизменяемый; блокировки и их снятие не нужны. */
static int image_lock(sqlite3_file *file, int level)
{
    (void)file;
    (void)level;
    return SQLITE_OK;
}


/* EN: Return no reserved lock for the immutable image.
 * RU: Вернуть отсутствие зарезервированной блокировки у образа. */
static int image_reserved(sqlite3_file *file, int *reserved)
{
    (void)file;
    *reserved = 0;
    return SQLITE_OK;
}


/* EN: Decline optional file controls; the pager reads only the captured file.
 * RU: Отклонить дополнительные операции; SQLite читает только закреплённый файл. */
static int image_control(sqlite3_file *file, int method, void *argument)
{
    (void)file;
    (void)method;
    (void)argument;
    return SQLITE_NOTFOUND;
}


/* EN: Mark the image immutable for SQLite's page cache.
 * RU: Отметить образ неизменяемым для кеша страниц SQLite. */
static int image_properties(sqlite3_file *file)
{
    (void)file;
    return SQLITE_IOCAP_IMMUTABLE;
}


/* EN: Adopt the prepared handle for one main database open. Refuse all sidecars.
 * RU: Принять подготовленный дескриптор для одной базы и отклонить служебные файлы. */
static int image_open(sqlite3_vfs *vfs, const char *path, sqlite3_file *file, int flags, int *out_flags)
{
    (void)vfs;
    (void)path;
    static const sqlite3_io_methods methods = {
        .iVersion = 1, .xClose = image_close, .xRead = image_read, .xFileSize = image_size,
        .xLock = image_lock, .xUnlock = image_lock, .xCheckReservedLock = image_reserved,
        .xFileControl = image_control, .xDeviceCharacteristics = image_properties,
    };
    ImageFile *opened = (ImageFile *)file;
    memset(opened, 0, sizeof(*opened));
    if (!opening_image || !(flags & SQLITE_OPEN_MAIN_DB) || !(flags & SQLITE_OPEN_READONLY) ||
        !dvm_vfs_move(&opened->image, &opening_image->image))
    {
        return SQLITE_CANTOPEN;
    }
    opened->length = opening_image->length;
    opened->base.pMethods = &methods;
    if (out_flags)
    {
        *out_flags = SQLITE_OPEN_READONLY;
    }
    return SQLITE_OK;
}


/* EN: Exclude host journal and WAL lookups from the image namespace.
 * RU: Исключить поиск журнала и WAL на хосте. */
static int image_access(sqlite3_vfs *vfs, const char *path, int flags, int *available)
{
    (void)vfs;
    (void)path;
    (void)flags;
    *available = 0;
    return SQLITE_OK;
}


/* EN: Report inability to delete any path through a read-only image backend.
 * RU: Отклонить удаление любого пути через backend образа. */
static int image_delete(sqlite3_vfs *vfs, const char *path, int sync)
{
    (void)vfs;
    (void)path;
    (void)sync;
    return SQLITE_READONLY;
}


/* EN: Give the SQLite pager one local identifier with no host path resolution.
 * RU: Дать SQLite локальный идентификатор без разрешения пути хоста. */
static int image_path(sqlite3_vfs *vfs, const char *path, int size, char *out)
{
    (void)vfs;
    (void)path;
    static const char name[] = "/sqlite-image";
    if (size < (int)sizeof(name))
    {
        return SQLITE_CANTOPEN;
    }
    memcpy(out, name, sizeof(name));
    return SQLITE_OK;
}


/* EN: Register the immutable image backend once; reuse the Unix timing operations.
 * RU: Зарегистрировать backend образа один раз, сохраняя Unix-операции времени. */
static void image_register(void)
{
    sqlite3_vfs *base = sqlite3_vfs_find("unix");
    if (base)
    {
        image_vfs = *base;
        image_vfs.zName = "disvm-image";
        image_vfs.pNext = NULL;
        image_vfs.szOsFile = sizeof(ImageFile);
        image_vfs.xOpen = image_open;
        image_vfs.xAccess = image_access;
        image_vfs.xDelete = image_delete;
        image_vfs.xFullPathname = image_path;
        if (sqlite3_vfs_register(&image_vfs, 0) != SQLITE_OK)
        {
            image_vfs.zName = NULL;
        }
    }
}


/* EN: Consume one seekable source and open a standalone read-only SQLite image.
 * A WAL-format header is refused because the image carries no separate WAL.
 * RU: Принять seek-файл и открыть отдельный образ SQLite для чтения.
 * Заголовок в режиме WAL отклоняется, так как отдельного WAL у образа нет. */
DVM_Provider *dvm_volume_sqlite_image(DVM_VfsHandle *source, const char **error)
{
    ImageFile staged = {0};
    unsigned char header[20];
    *error = "cannot read a standalone SQLite image (checkpoint WAL before packaging)";
    if (!dvm_vfs_move(&staged.image, source) ||
        dvm_vfs_seek(&staged.image, 0, FVM_FILE_SEEK_END, &staged.length) != FVM_OK ||
        image_read(&staged.base, header, (int)sizeof(header), 0) != SQLITE_OK ||
        memcmp(header, "SQLite format 3", 16) || header[18] != 1 || header[19] != 1)
    {
        dvm_vfs_close(&staged.image);
        dvm_vfs_close(source);
        return NULL;
    }
    *error = "cannot initialize SQLite image backend";
    DVM_Provider *provider = NULL;
    if (!opening_image && !pthread_once(&image_once, image_register) && image_vfs.zName)
    {
        opening_image = &staged;
        provider = dvm_sqlite_open_volume("sqlite-image", image_vfs.zName, NULL, 0, 0, error);
        opening_image = NULL;
    }
    dvm_vfs_close(&staged.image);
    return provider;
}
