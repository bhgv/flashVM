/* Copyright (c) 2026 bhgv
 * EN: Private destination staging between capture validation and child publication.
 * RU: Приватная подготовка получателя между проверкой и публикацией потомка.
 */
#ifndef DVM_MIGRATION_RESTORE_H
#define DVM_MIGRATION_RESTORE_H
#include "state.h"
#ifdef DVM_TERMINAL_LAUNCH
#include "terminal_launch/paired_ui.h"
#endif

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


/* EN/RU: One private stack and logical native owner to publish.
 * Отдельный приватный стек и логический владелец для публикации. */
typedef struct RestoreResident
{
    REG registers; /* Roots and registers transferred once to a new owner. */
    RestoreFrame *frames; /* Outermost to innermost. */
    uint32_t frame_count; /* Number of active Dis frames. */
    uint32_t xpc; /* Optional original exception coordinate. */
    uint32_t parent; /* Prior resident index, or UINT32_MAX. */
    uint32_t wait_rank; /* One-based position of a withdrawn local wait, or zero. */
    uint32_t file_owner; /* First resident using the same descriptor view. */
    uint32_t hidden_files; /* Explicitly absent descriptor numbers. */
    uint32_t reserved_files; /* Descriptor numbers reserved for native grants. */
    uint32_t guest_pid; /* Original process-control identity. */
    struct DVM_LaunchFiles *files; /* Owned descriptor table on its first resident. */
    int published; /* The native owner is responsible for destruction. */
} RestoreResident;


/* EN/RU: Private destination resources, consumed once on resume. / Приватные ресурсы получателя для одного возобновления. */
typedef struct MigrationRestore
{
    struct DVM_Namespace *libraries; /* Borrowed approved lookup namespace during preparation. */
    int graph; /* Shared graph format from DVMCONT2 onward. */
    int file_tables; /* The continuation has explicit descriptor views. */
    int script_scope; /* Recreate the migrated root's inherited script inbox. */
    uint32_t last_pid; /* Last allocated portable identity, including retired children. */
    RestoreResident *residents; /* Private source-shaped group. */
    uint32_t resident_count; /* Number of decoded resident descriptors. */
    uint32_t wait_count; /* Number of waiting instructions to replay in original order. */
    RestoreImage *images; /* Exact code definitions for the graph. */
    uint32_t image_count; /* Number of allocated image entries. */
    Module *module; /* Legacy parsed module, or borrowed first graph image. */
    const unsigned char *image; /* Borrowed from the immutable, session-owned upload. */
    size_t image_size;
    Modlink *link;
    int link_rooted;
    int published;
    RestoreRegion mp;
    RestoreObject *objects;
    uint32_t object_count;
#ifdef DVM_TERMINAL_LAUNCH
    int paired; /* Continuation requires the exact native presentation lease. */
    uint32_t ui_input; /* Index of the restored local receive channel. */
    uint32_t ui_output; /* Index of the restored local send channel. */
    uint32_t ui_fresh; /* Original startup's new-document flag. */
    char ui_document[DVM_NS_PATH_LIMIT]; /* Copied startup value visible to Unibus.path. */
    PairedUi *ui; /* Preparation reference before activation. */
#endif
} MigrationRestore;

/* EN/RU: Decode legacy and graph records. / Разобрать прежние записи и граф. */
int dvm_migration_read_state(MigrationRestore *, const char *, MigrationRead);
int dvm_migration_read_region(MigrationRead *, RestoreRegion *);

/* EN/RU: Allocate known frame descriptors and attach saved links. / Создать кадры и восстановить ссылки. */
int dvm_migration_allocate_stack(MigrationRestore *, RestoreResident *);
void dvm_migration_free_stack(RestoreResident *);

/* EN/RU: Recreate an exact symbol table through the normal linker. / Восстановить символы штатным линкером. */
Modlink *dvm_migration_restore_binding(MigrationRestore *, const RestoreObject *);

/* EN/RU: Allocate a builtin FD wrapper whose capability is attached in preparation.
 * Создать оболочку builtin FD, получающую полномочие при подготовке. */
void *dvm_migration_restore_fd(const RestoreObject *);

/* EN/RU: Build local channels and attach their buffers and array views.
 * Создать локальные каналы и подключить их буферы и срезы. */
void *dvm_migration_restore_channel(MigrationRestore *, const RestoreObject *);
void *dvm_migration_restore_view(MigrationRestore *, const RestoreObject *);
int dvm_migration_attach_channel(MigrationRestore *, RestoreObject *);

/* EN: Validate all edits and materialize scalar bytes and typed edges.
 * RU: Проверить все правки и разместить скаляры и типизированные связи. */
int dvm_migration_restore_regions(MigrationRestore *);

/* EN: Remove a private region's installed strong edges before releasing unpublished objects.
 * RU: Удалить сильные связи области перед освобождением неопубликованных объектов. */
void dvm_migration_discard_region(RestoreRegion);
#endif
