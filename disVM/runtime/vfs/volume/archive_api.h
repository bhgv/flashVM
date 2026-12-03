/* Copyright (c) 2026 bhgv
 * EN: Public libarchive 3 ABI used by hosted Linux archive volumes.
 * RU: Публичный ABI libarchive 3, используемый томами архивов в Linux.
 */
#ifndef DVM_VOLUME_ARCHIVE_API_H
#define DVM_VOLUME_ARCHIVE_API_H
#include <stdint.h>
#include <sys/types.h>

struct archive;
struct archive_entry;
typedef ssize_t ArchiveRead(struct archive *, void *, const void **);
typedef int64_t ArchiveOffset(struct archive *, void *, int64_t);
typedef int64_t ArchiveSeek(struct archive *, void *, int64_t, int);
typedef int ArchiveEvent(struct archive *, void *);

#define DVM_ARCHIVE_FUNCTIONS(X) \
    X(struct archive *, archive_read_new, (void)) \
    X(int, archive_read_support_filter_gzip, (struct archive *)) \
    X(int, archive_read_support_format_zip, (struct archive *)) \
    X(int, archive_read_support_format_tar, (struct archive *)) \
    X(int, archive_read_support_format_iso9660, (struct archive *)) \
    X(int, archive_read_set_seek_callback, (struct archive *, ArchiveSeek *)) \
    X(int, archive_read_open2, (struct archive *, void *, ArchiveEvent *, ArchiveRead *, ArchiveOffset *, ArchiveEvent *)) \
    X(int, archive_read_next_header, (struct archive *, struct archive_entry **)) \
    X(ssize_t, archive_read_data, (struct archive *, void *, size_t)) \
    X(int, archive_read_free, (struct archive *)) \
    X(const char *, archive_entry_pathname_utf8, (struct archive_entry *)) \
    X(const char *, archive_entry_pathname, (struct archive_entry *)) \
    X(mode_t, archive_entry_filetype, (struct archive_entry *)) \
    X(mode_t, archive_entry_perm, (struct archive_entry *)) \
    X(int64_t, archive_entry_size, (struct archive_entry *)) \
    X(time_t, archive_entry_mtime, (struct archive_entry *)) \
    X(const char *, archive_entry_hardlink, (struct archive_entry *))

typedef struct ArchiveApi
{
#define DVM_ARCHIVE_FIELD(result, name, args) result (*name) args;
    DVM_ARCHIVE_FUNCTIONS(DVM_ARCHIVE_FIELD)
#undef DVM_ARCHIVE_FIELD
} ArchiveApi;

#endif
