/* Copyright (c) 2026 bhgv
 * EN: Fingerprint the installed object whose addresses appear in a report.
 * RU: Сопоставлять адреса отчёта с конкретным установленным бинарником.
 */
#ifndef IDE_NATIVE_IDENTITY_H
#define IDE_NATIVE_IDENTITY_H /* Private Linux ELF report identity. */
#include <stdint.h>
#include <sys/stat.h>

#define IDE_NATIVE_FNV_OFFSET (((uint64_t)0xcbf29ce4UL << 32) | 0x84222325UL) /* Initial metadata hash. */
#define IDE_NATIVE_FNV_PRIME (((uint64_t)0x100UL << 32) | 0x1b3UL)          /* Metadata hash multiplier. */


/* EN: Hash immutable file metadata from status. Replaced or rebuilt objects
 * should fail the UI's check before their old offsets are sent to a symbolizer.
 * RU: Хешировать метаданные status. При замене или пересборке файла IDE
 * отбрасывает старые смещения до передачи символизатору. */
static uint64_t ide_native_identity(const struct stat *status)
{
    uint64_t fields[5];
    uint64_t id = IDE_NATIVE_FNV_OFFSET;
    unsigned i;
    fields[0] = (uint64_t)status->st_dev;
    fields[1] = (uint64_t)status->st_ino;
    fields[2] = (uint64_t)status->st_size;
    fields[3] = (uint64_t)status->st_mtim.tv_sec;
    fields[4] = (uint64_t)status->st_mtim.tv_nsec;
    for (i = 0; i < sizeof(fields) / sizeof(*fields); ++i)
    {
        id = (id ^ fields[i]) * IDE_NATIVE_FNV_PRIME;
    }
    return id;
}
#endif
