/* Copyright (c) 2026 bhgv
 * EN: Private destination staging between capture validation and child publication.
 * RU: Приватная подготовка получателя между проверкой и публикацией потомка.
 */
#ifndef DVM_MIGRATION_RESTORE_H
#define DVM_MIGRATION_RESTORE_H
#include "state.h"

/* EN/RU: Bounded wire fields and local owning region. / Проверенные границы и локальная область. */
typedef struct RestoreRegion
{
    const unsigned char *values;
    const unsigned char *fixups;
    uint32_t size;
    uint32_t count;
    unsigned char *data;
    Type *type;
    unsigned start;
} RestoreRegion;

/* EN/RU: A private stack extent linked into the destination registers. / Приватный сегмент стека получателя. */
typedef struct RestoreFrame
{
    RestoreRegion region;
    uint32_t pc;
    Type *type;
} RestoreFrame;

/* EN/RU: Rooted allocation ledger for a decoded graph node. / Журнал корня для узла графа. */
typedef struct RestoreObject
{
    RestoreRegion region;
    void *value;
    uint32_t kind;
    uint32_t descriptor;
    uint32_t count;
    int rooted;
} RestoreObject;

/* EN/RU: Private destination resources, consumed once on resume. / Приватные ресурсы получателя для одного возобновления. */
typedef struct MigrationRestore
{
    REG registers;
    Module *module;
    const unsigned char *image; /* Borrowed from the immutable, session-owned upload. */
    size_t image_size;
    Modlink *link;
    int link_rooted;
    int published;
    RestoreRegion mp;
    RestoreFrame frames[DVM_MIGRATION_FRAMES]; /* Outermost to innermost. */
    unsigned frame_count;
    RestoreObject *objects;
    uint32_t object_count;
} MigrationRestore;

/* EN: Validate all edits and materialize scalar bytes and typed edges.
 * RU: Проверить все правки и разместить скаляры и типизированные связи. */
int dvm_migration_restore_regions(MigrationRestore *);

/* EN: Remove a private region's installed strong edges before releasing unpublished objects.
 * RU: Удалить сильные связи области перед освобождением неопубликованных объектов. */
void dvm_migration_discard_region(RestoreRegion);
#endif
