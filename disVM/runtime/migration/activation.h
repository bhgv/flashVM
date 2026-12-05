/* Copyright (c) 2026 bhgv
 * EN: Native activation gate for the reconstructed job's dedicated residents.
 * RU: Нативный шлюз запуска восстановленных выделенных резидентов.
 */
#ifndef DVM_MIGRATION_ACTIVATION_H
#define DVM_MIGRATION_ACTIVATION_H
#include <stdint.h>

struct Prog;
struct DVM_MigrationGroup;
struct DVM_LaunchHandoff;
struct DVM_LaunchCompletion;
struct DVM_LaunchFiles;
struct DVM_MigrationIds;

/* EN/RU: Borrowed owner inputs before publication. / Заимствованные параметры до публикации владельца. */
typedef struct DVM_RestoredOwner
{
    struct DVM_LaunchFiles *files; /* Optional member-specific descriptor view. */
    struct DVM_MigrationIds *ids; /* Optional shared portable PID counter. */
    int pid; /* Original guest-visible PID, or zero for an earlier snapshot. */
} DVM_RestoredOwner;

/* EN: Pin an earlier admission across another hop. The caller already owns a live reference.
 * RU: Удержать предыдущий запуск при следующем переносе. Вызывающий уже владеет живой ссылкой. */
int dvm_migration_completion_retain(struct DVM_MigrationGroup *);

/* EN: Drop an owned admission reference, contributing the last hop's result on failure.
 * RU: Снять свою ссылку запуска, учтя отказ последнего перехода. */
void dvm_migration_completion_release(struct DVM_MigrationGroup *, int failed);
struct MigrationRestore;

/* EN/RU: Held, committed or aborted. / Удержано, запущено или отменено. */
int dvm_migration_activation_state(const struct DVM_MigrationGroup *);


/* EN: Permit the next pending instruction in queue order, then permit all residents.
 * RU: Допустить следующее ожидание в порядке очереди, затем всех резидентов. */
int dvm_migration_replay_ready(const struct DVM_MigrationGroup *, uint32_t rank);


/* EN: Complete the calling owner's first pending instruction. Return whether it was sequenced.
 * RU: Завершить первое ожидание вызывающего владельца. Вернуть признак упорядоченного запуска. */
int dvm_migration_replay_done(struct Prog *);

/* EN: Create all dedicated owners without dispatch, then release their shared native gate.
 * RU: Создать всех выделенных владельцев без dispatch и открыть общий нативный шлюз. */
int dvm_migration_activate(struct MigrationRestore *, struct DVM_LaunchHandoff *,
    const struct DVM_LaunchCompletion *);
#endif
