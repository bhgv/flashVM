/* Copyright (c) 2026 bhgv
 * EN: Compact immutable directory index and shared read-only volume handles.
 * RU: Компактный неизменяемый индекс каталогов и общие дескрипторы для чтения.
 */
#ifndef DVM_VOLUME_TREE_H
#define DVM_VOLUME_TREE_H
#include "volume.h"
#include "vfs/namespace.h"

typedef struct DVM_VolumeEntry
{
    char *path; /* Owned canonical UTF-8 name relative to the root. */
    uint64_t size; /* Byte length for a regular file. */
    uint64_t modified; /* Signed UNIX seconds as an unsigned bit pattern. */
    unsigned mode; /* Low nine permissions, zero write bits. */
    int directory; /* One for directory, zero for ordinary file. */
    size_t ordinal; /* Backend-selected entry number, zero for inferred directories. */
    size_t children; /* Index of the first child, or SIZE_MAX. */
    size_t next; /* Index of the next direct sibling, or SIZE_MAX. */
} DVM_VolumeEntry;

typedef struct DVM_VolumeReader
{
    void *(*open)(void *state, const DVM_VolumeEntry *entry); /* Own a reader for one ordinary file. */
    FVM_Result (*read)(void *reader, long position, void *bytes, size_t count, size_t *received);
    void (*close)(void *reader); /* Consume a reader. */
    void (*destroy)(void *state); /* Consume the backend once no handles remain. */
} DVM_VolumeReader;

typedef struct DVM_VolumeTree
{
    DVM_VolumeEntry *entries; /* Owned array, sorted before publication. */
    size_t count; /* Number of live entries. */
    size_t capacity; /* Number of allocated slots. */
    const DVM_VolumeReader *reader; /* Immutable backend operations. */
    void *state; /* Owned backend. */
} DVM_VolumeTree;

int dvm_volume_cancelled(void);
int dvm_volume_path(const char *name, char path[DVM_NS_PATH_LIMIT]);
void dvm_volume_info(FVM_FileInfo *info, const char *name, uint64_t identity, uint64_t size,
    uint64_t modified, unsigned mode, int directory);
FVM_Result dvm_volume_seek(long *cursor, uint64_t size, long offset, int origin, long *position);
unsigned dvm_volume_mode(const char *path, unsigned mode, int directory, int writable);
void *dvm_volume_library(const char *const *names);
int dvm_volume_symbol(void *library, const char *name, void *slot, size_t size);

DVM_VolumeTree *dvm_volume_tree_new(const DVM_VolumeReader *reader, void *state);
void dvm_volume_tree_destroy(void *state);
int dvm_volume_tree_add(DVM_VolumeTree *tree, const char *path, uint64_t size, uint64_t modified,
    unsigned mode, int directory, size_t ordinal);
size_t dvm_volume_tree_find(const DVM_VolumeTree *tree, const char *path);
int dvm_volume_tree_index(DVM_VolumeTree *tree);
DVM_Provider *dvm_volume_tree_publish(DVM_VolumeTree *tree, int local_code);

#endif
