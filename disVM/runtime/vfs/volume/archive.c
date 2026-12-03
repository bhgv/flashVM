/* Copyright (c) 2026 bhgv
 * EN: Mount ZIP, TAR, gzip-compressed TAR and ISO9660 without external extraction.
 * RU: Монтировать ZIP, TAR, TAR с gzip и ISO9660 без распаковки во внешнюю ФС.
 */
#include "archive_api.h"
#include "tree.h"
#include "channel_sync.h"
#include <dlfcn.h>
#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

enum
{
    ArchiveOk = 0,     /* libarchive: successful operation. */
    ArchiveEof = 1,    /* libarchive: clean end of headers. */
    ArchiveFatal = -30 /* libarchive: client seek or decoder failure. */
};

typedef struct ArchiveVolume
{
    void *library; /* Owned loader reference. */
    ArchiveApi api; /* Bound public entry points. */
    locale_t utf8; /* Owned decoding locale; active only during libarchive header calls. */
    DVM_VfsHandle image; /* Owned seekable file, never reopened by path. */
    FVM_PortSync *lock; /* Serializes only a seek/read on the shared image. */
    long length; /* Image extent observed at mount. */
} ArchiveVolume;

typedef struct ArchiveCursor
{
    ArchiveVolume *volume; /* Borrowed under the filesystem lifetime. */
    const DVM_VolumeEntry *entry; /* Borrowed immutable record, NULL while indexing. */
    struct archive *codec; /* Owned decoder. */
    long source; /* Next absolute offset in the image. */
    long decoded; /* Next uncompressed offset in this entry. */
    unsigned char buffer[32768]; /* Stable storage until the next libarchive read callback. */
} ArchiveCursor;


/* EN: Bind the supported public API; the provider owns library cleanup on any result.
 * RU: Связать поддерживаемый публичный API; провайдер освобождает библиотеку при любом исходе. */
static int load_archive_api(ArchiveVolume *volume)
{
    static const char *const names[] = {"libarchive.so.13", "libarchive.so", NULL};
    volume->library = dvm_volume_library(names);
    if (!volume->library)
    {
        return 0;
    }
#define DVM_ARCHIVE_BIND(result, name, args) \
    if (!dvm_volume_symbol(volume->library, #name, &volume->api.name, sizeof(volume->api.name))) return 0;
    DVM_ARCHIVE_FUNCTIONS(DVM_ARCHIVE_BIND)
#undef DVM_ARCHIVE_BIND
    return 1;
}


/* EN: Supply the decoder with one bounded read on the held image; borrow cursor and output.
 * RU: Передать декодеру ограниченную порцию закреплённого образа; курсор и выход заимствуются. */
static ssize_t image_read(struct archive *codec, void *client, const void **bytes)
{
    (void)codec;
    ArchiveCursor *cursor = client;
    ArchiveVolume *volume = cursor->volume;
    size_t count = (size_t)(volume->length - cursor->source), received = 0;
    long position;
    *bytes = cursor->buffer;
    if (dvm_volume_cancelled())
    {
        return -1;
    }
    if (!count)
    {
        return 0;
    }
    if (count > sizeof(cursor->buffer))
    {
        count = sizeof(cursor->buffer);
    }
    fvm_port_sync_lock(volume->lock);
    FVM_Result status = dvm_volume_cancelled() ? FVM_ERROR :
        dvm_vfs_seek(&volume->image, cursor->source, FVM_FILE_SEEK_START, &position);
    if (status == FVM_OK)
    {
        status = dvm_vfs_read(&volume->image, cursor->buffer, count, &received);
    }
    fvm_port_sync_unlock(volume->lock);
    if (status != FVM_OK || !received)
    {
        return -1;
    }
    cursor->source += (long)received;
    return (ssize_t)received;
}


/* EN: Skip at most the available image bytes in the decoder's private source position.
 * RU: Пропустить не больше доступных байтов, меняя лишь позицию источника декодера. */
static int64_t image_skip(struct archive *codec, void *client, int64_t count)
{
    (void)codec;
    ArchiveCursor *cursor = client;
    long remaining = cursor->volume->length - cursor->source;
    if (count <= 0)
    {
        return 0;
    }
    if (count > remaining)
    {
        count = remaining;
    }
    cursor->source += (long)count;
    return count;
}


/* EN: Seek within the frozen image extent, without touching other readers.
 * RU: Изменить смещение в зафиксированных пределах образа, не затрагивая другие курсоры. */
static int64_t image_seek(struct archive *codec, void *client, int64_t offset, int origin)
{
    (void)codec;
    ArchiveCursor *cursor = client;
    long length = cursor->volume->length;
    long position = cursor->source;
    return offset >= LONG_MIN && offset <= LONG_MAX &&
        dvm_volume_seek(&position, (uint64_t)length, (long)offset, origin, &position) == FVM_OK &&
        position <= length ? (cursor->source = position) : ArchiveFatal;
}


/* EN: Reset a borrowed cursor to a fresh decoder at the start of its held source.
 * RU: Вернуть заимствованный курсор в начало источника с новым декодером. */
static int reset_codec(ArchiveCursor *cursor)
{
    ArchiveApi *api = &cursor->volume->api;
    if (cursor->codec)
    {
        api->archive_read_free(cursor->codec);
    }
    cursor->source = cursor->decoded = 0;
    struct archive *codec = cursor->codec = api->archive_read_new();
    return codec && api->archive_read_support_filter_gzip(codec) == ArchiveOk &&
        api->archive_read_support_format_zip(codec) == ArchiveOk &&
        api->archive_read_support_format_tar(codec) == ArchiveOk &&
        api->archive_read_support_format_iso9660(codec) == ArchiveOk &&
        api->archive_read_set_seek_callback(codec, image_seek) == ArchiveOk &&
        api->archive_read_open2(codec, cursor, NULL, image_read, image_skip, NULL) == ArchiveOk;
}


/* EN: Normalize a decoder-owned entry name before the next header retires it.
 * RU: Нормализовать имя записи декодера до его замены следующим заголовком. */
static int entry_path(ArchiveApi *api, struct archive_entry *entry, char path[DVM_NS_PATH_LIMIT])
{
    const char *name = api->archive_entry_pathname_utf8(entry);
    return dvm_volume_path(name ? name : api->archive_entry_pathname(entry), path);
}


/* EN: Position a fresh decoder at the indexed file; recheck the held header identity.
 * RU: Найти файл в новом декодере и сверить метаданные закреплённого заголовка. */
static int select_entry(ArchiveCursor *cursor)
{
    struct archive_entry *header = NULL;
    ArchiveApi *api = &cursor->volume->api;
    const DVM_VolumeEntry *entry = cursor->entry;
    char path[DVM_NS_PATH_LIMIT];
    locale_t saved = uselocale(cursor->volume->utf8);
    int ok = reset_codec(cursor);
    for (size_t i = 0; ok && i < entry->ordinal; i++)
    {
        ok = !dvm_volume_cancelled() && api->archive_read_next_header(cursor->codec, &header) == ArchiveOk;
    }
    ok = ok && api->archive_entry_filetype(header) == S_IFREG && !api->archive_entry_hardlink(header) &&
        api->archive_entry_size(header) == (int64_t)entry->size &&
        entry_path(api, header, path) && !strcmp(path, entry->path);
    uselocale(saved);
    return ok;
}


/* EN: Consume the owned cursor, including any partially initialized decoder.
 * RU: Освободить курсор с декодером, в том числе частично инициализированным. */
static void archive_cursor_close(void *state)
{
    ArchiveCursor *cursor = state;
    if (cursor->codec)
    {
        cursor->volume->api.archive_read_free(cursor->codec);
    }
    free(cursor);
}


/* EN: Return an owned cursor for one borrowed indexed file.
 * RU: Вернуть самостоятельный курсор одного файла из закреплённого индекса. */
static void *archive_cursor_open(void *state, const DVM_VolumeEntry *entry)
{
    ArchiveCursor *cursor = calloc(1, sizeof(*cursor));
    if (!cursor)
    {
        return NULL;
    }
    cursor->volume = state;
    cursor->entry = entry;
    if (!select_entry(cursor))
    {
        archive_cursor_close(cursor);
        return NULL;
    }
    return cursor;
}


/* EN: Read uncompressed bytes at a logical file offset; replay only when seeking backwards.
 * RU: Прочитать распакованные байты со смещения файла; при обратном seek повторить декодирование. */
static FVM_Result archive_cursor_read(void *state, long position, void *bytes, size_t count, size_t *received)
{
    ArchiveCursor *cursor = state;
    ArchiveApi *api = &cursor->volume->api;
    unsigned char discard[8192];
    *received = 0;
    if ((!cursor->codec || position < cursor->decoded) && !select_entry(cursor))
    {
        if (cursor->codec)
        {
            api->archive_read_free(cursor->codec);
            cursor->codec = NULL;
        }
        return FVM_ERROR;
    }
    while (cursor->decoded < position)
    {
        if (dvm_volume_cancelled())
        {
            return FVM_ERROR;
        }
        size_t step = (size_t)(position - cursor->decoded);
        ssize_t skipped = api->archive_read_data(cursor->codec, discard, step < sizeof(discard) ? step : sizeof(discard));
        if (skipped <= 0)
        {
            return FVM_ERROR;
        }
        cursor->decoded += (long)skipped;
    }
    ssize_t actual = api->archive_read_data(cursor->codec, bytes, count);
    if (actual <= 0)
    {
        return FVM_ERROR;
    }
    *received = (size_t)actual;
    cursor->decoded += (long)actual;
    return FVM_OK;
}


/* EN: Consume an archive backend after its last cursor and index reference.
 * RU: Освободить backend архива после последнего курсора и ссылки на индекс. */
static void archive_destroy(void *state)
{
    ArchiveVolume *volume = state;
    dvm_vfs_close(&volume->image);
    if (volume->utf8)
    {
        freelocale(volume->utf8);
    }
    if (volume->lock)
    {
        fvm_port_sync_destroy(volume->lock);
    }
    if (volume->library)
    {
        dlclose(volume->library);
    }
    free(volume);
}


/* EN: Index headers using one temporary reader; omit links and special filesystem objects.
 * RU: Построить индекс заголовков временным курсором; пропустить ссылки и специальные узлы. */
static int scan_archive(DVM_VolumeTree *tree)
{
    ArchiveCursor *cursor = calloc(1, sizeof(*cursor));
    if (!cursor)
    {
        return 0;
    }
    cursor->volume = tree->state;
    ArchiveApi *api = &cursor->volume->api;
    int status = ArchiveFatal;
    size_t ordinal = 0;
    struct archive_entry *header;
    locale_t saved = uselocale(cursor->volume->utf8);
    if (reset_codec(cursor))
    {
        while ((status = api->archive_read_next_header(cursor->codec, &header)) == ArchiveOk)
        {
            mode_t type = api->archive_entry_filetype(header);
            int directory = type == S_IFDIR;
            ordinal++;
            if ((!directory && type != S_IFREG) || api->archive_entry_hardlink(header))
            {
                continue;
            }
            char path[DVM_NS_PATH_LIMIT];
            int64_t length = directory ? 0 : api->archive_entry_size(header);
            if (length < 0 || length > LONG_MAX || !entry_path(api, header, path) ||
                !dvm_volume_tree_add(tree, path, (uint64_t)length, (uint64_t)api->archive_entry_mtime(header),
                    api->archive_entry_perm(header), directory, ordinal))
            {
                status = ArchiveFatal;
                break;
            }
        }
    }
    archive_cursor_close(cursor);
    uselocale(saved);
    return status == ArchiveEof;
}


/* EN: Consume the seekable image and return an owned provider or a static error.
 * local_code carries an explicit host grant. Indexing may block outside VM locks.
 * RU: Принять образ с seek и вернуть провайдер либо статическую ошибку.
 * local_code передаёт разрешение хоста. Индексация может ждать вне замков VM. */
DVM_Provider *dvm_volume_archive_handle(DVM_VfsHandle *image, int local_code, const char **error)
{
    static const DVM_VolumeReader reader = {
        .open = archive_cursor_open, .read = archive_cursor_read, .close = archive_cursor_close,
        .destroy = archive_destroy,
    };
    FVM_FileInfo metadata;
    ArchiveVolume *volume = calloc(1, sizeof(*volume));
    *error = "cannot allocate archive volume";
    if (!volume)
    {
        dvm_vfs_close(image);
        return NULL;
    }
    if (!dvm_vfs_move(&volume->image, image))
    {
        dvm_vfs_close(image);
        free(volume);
        return NULL;
    }
    *error = "cannot load libarchive 3 (libarchive.so.13)";
    if (!load_archive_api(volume))
    {
        archive_destroy(volume);
        return NULL;
    }
    *error = "cannot create UTF-8 archive decoding locale";
    volume->utf8 = newlocale(LC_CTYPE_MASK, "C.UTF-8", (locale_t)0);
    if (!volume->utf8)
    {
        volume->utf8 = newlocale(LC_CTYPE_MASK, "en_US.UTF-8", (locale_t)0);
    }
    if (!volume->utf8)
    {
        archive_destroy(volume);
        return NULL;
    }
    *error = "cannot open archive image";
    volume->lock = fvm_port_sync_create();
    long position;
    if (!volume->lock || dvm_vfs_info(&volume->image, &metadata) != FVM_OK || metadata.directory ||
        dvm_vfs_seek(&volume->image, 0, FVM_FILE_SEEK_END, &position) != FVM_OK || position < 0)
    {
        archive_destroy(volume);
        return NULL;
    }
    volume->length = position;
    DVM_VolumeTree *tree = dvm_volume_tree_new(&reader, volume);
    if (!tree)
    {
        archive_destroy(volume);
        return NULL;
    }
    *error = "invalid archive, unsupported format, or conflicting archive paths";
    DVM_Provider *provider = scan_archive(tree) ? dvm_volume_tree_publish(tree, local_code) : NULL;
    if (!provider)
    {
        dvm_volume_tree_destroy(tree);
    }
    return provider;
}


/* EN: Open a trusted host path and hand its independent descriptor to the archive driver.
 * RU: Открыть путь хоста и передать его независимый дескриптор драйверу архива. */
DVM_Provider *dvm_volume_archive(const char *file, const char **error)
{
    FVM_PortFile *native = NULL;
    DVM_VfsHandle image = {0};
    *error = "cannot open archive image";
    if (fvm_port_file_open(file, "r", &native) != FVM_OK || !dvm_vfs_adopt(&image, native, NULL))
    {
        fvm_port_file_close(native);
        return NULL;
    }
    return dvm_volume_archive_handle(&image, 1, error);
}
