/* Copyright (c) 2026 bhgv
 * EN: Native activation gate for the reconstructed job's dedicated residents.
 * RU: Нативный шлюз запуска восстановленных выделенных резидентов.
 */
#ifndef DVM_MIGRATION_ACTIVATION_H
#define DVM_MIGRATION_ACTIVATION_H

struct DVM_MigrationGroup;
struct DVM_LaunchHandoff;
struct DVM_LaunchCompletion;
struct MigrationRestore;

/* EN/RU: Held, committed or aborted. / Удержано, запущено или отменено. */
int dvm_migration_activation_state(const struct DVM_MigrationGroup *);

/* EN: Create all dedicated owners without dispatch, then release their shared native gate.
 * RU: Создать всех выделенных владельцев без dispatch и открыть общий нативный шлюз. */
int dvm_migration_activate(struct MigrationRestore *, struct DVM_LaunchHandoff *,
    const struct DVM_LaunchCompletion *);
#endif
