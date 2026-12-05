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
    uint32_t pc; /* Code position in the frame's instance. */
    uint32_t instance; /* Graph node of the active module. */
    uint32_t switched; /* The frame owns the caller's saved module. */
    uint32_t ordinal; /* Frame descriptor before instance resolution. */
    Type *type; /* Borrowed from the restored image. */
} RestoreFrame;

/* EN/RU: Rooted allocation ledger for a decoded graph node. / Журнал корня для узла графа. */
typedef struct RestoreObject
{
    RestoreRegion region;
    void *value;
    uint32_t kind;
    uint32_t descriptor;
    uint32_t scope; /* Image ordinal for types and module instances. */
    uint32_t count;
    int rooted;
} RestoreObject;

/* EN/RU: One owned parsed image and its exact bytes. / Один разобранный образ и точные байты. */
typedef struct RestoreImage
{
    Module *module; /* Owned until all graph roots are released. */
    const unsigned char *bytes; /* Borrowed from the staged upload. */
    uint32_t size; /* Exact Dis image length. */
} RestoreImage;


/* EN/RU: Private destination resources, consumed once on resume. / Приватные ресурсы получателя для одного возобновления. */
typedef struct MigrationRestore
{
    REG registers;
    int graph; /* DVMCONT2 graph format. */
    uint32_t xpc; /* Optional original exception coordinate. */
    RestoreImage *images; /* Exact code definitions for the graph. */
    uint32_t image_count; /* Number of allocated image entries. */
    Module *module; /* Legacy parsed module, or borrowed first graph image. */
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

/* EN/RU: Decode legacy and graph records. / Разобрать прежние записи и граф. */
int dvm_migration_read_state(MigrationRestore *, const char *, MigrationRead);
int dvm_migration_read_region(MigrationRead *, RestoreRegion *);

/* EN/RU: Allocate known frame descriptors and attach saved links. / Создать кадры и восстановить ссылки. */
int dvm_migration_allocate_stack(MigrationRestore *);
void dvm_migration_free_stack(MigrationRestore *);

/* EN/RU: Recreate an exact symbol table through the normal linker. / Восстановить символы штатным линкером. */
Modlink *dvm_migration_restore_binding(MigrationRestore *, const RestoreObject *);

/* EN: Validate all edits and materialize scalar bytes and typed edges.
 * RU: Проверить все правки и разместить скаляры и типизированные связи. */
int dvm_migration_restore_regions(MigrationRestore *);

/* EN: Remove a private region's installed strong edges before releasing unpublished objects.
 * RU: Удалить сильные связи области перед освобождением неопубликованных объектов. */
void dvm_migration_discard_region(RestoreRegion);
#endif
