/* Copyright (c) 2026 bhgv
 * EN: Keep exact VFS capabilities as existing Styx caller grants during a continuation.
 * RU: Удерживать точные полномочия VFS как выдачи клиента Styx во время переноса.
 */
#ifndef DVM_MIGRATION_GRANTS_H
#define DVM_MIGRATION_GRANTS_H
#include <stdint.h>

struct DVM_Provider;
struct DVM_CloseJob;
struct Capture;
struct SourceObject;
struct RestoreObject;
struct DvmPairedRelay;


/* EN/RU: Own a native projection and its retirement reservation for one cut.
 * Владеть нативной проекцией и резервом её закрытия для одной остановки. */
typedef struct MigrationGrants
{
    struct DVM_Provider *root; /* Frozen VFS directory over source capabilities. */
    struct DVM_CloseJob *retire; /* Preallocated native close operation. */
    uint32_t private_files; /* Exact set of private descriptors referenced by the snapshot. */
    struct DvmPairedRelay *ui_relay; /* Borrowed from root, NULL for an ordinary cut. */
} MigrationGrants;


/* EN: Recognize an exact immutable VFS capability and borrow its root.
 * RU: Распознать точное неизменяемое полномочие VFS и заимствовать его корень. */
int dvm_migration_source_grant(const struct Capture *, struct SourceObject *, const void *);


/* EN: Own the frozen source capability projection in out without doing provider I/O.
 * RU: Удержать в out проекцию остановленных полномочий без ввода-вывода провайдера. */
int dvm_migration_grants_capture(const struct Capture *, MigrationGrants *out);


/* EN: Clear and queue the owned projection for native cleanup without provider I/O.
 * RU: Обнулить и передать свою проекцию на нативное закрытие без ввода-вывода. */
void dvm_migration_grants_clear(MigrationGrants *);


/* EN: Allocate an exact local shell for the validated wire node, or return H.
 * RU: Создать точную локальную оболочку проверенного узла либо вернуть H. */
void *dvm_migration_restore_grant(const struct RestoreObject *);


/* EN: Attach the exact grant from the borrowed caller VFS before publication.
 * RU: Подключить точную выдачу из заимствованной VFS клиента до публикации. */
int dvm_migration_attach_grant(const struct RestoreObject *, struct DVM_Provider *);
#endif
