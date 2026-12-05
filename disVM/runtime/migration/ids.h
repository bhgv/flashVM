/* Copyright (c) 2026 bhgv
 * EN: Preserve guest process identities within a restored job.
 * RU: Сохранять гостевые идентичности процессов внутри восстановленной задачи.
 */
#ifndef DVM_MIGRATION_IDS_H
#define DVM_MIGRATION_IDS_H
struct Prog;
typedef struct DVM_MigrationIds DVM_MigrationIds;

/* EN: Create an owned counter starting above the source's last issued guest PID.
 * RU: Создать счётчик с продолжением после последнего гостевого PID источника. */
DVM_MigrationIds *dvm_migration_ids_create(int last);

/* EN: Pin or release a borrowed identity space. NULL denotes original native PIDs.
 * RU: Закрепить или отпустить пространство идентичностей. NULL означает исходные нативные PID. */
int dvm_migration_ids_retain(DVM_MigrationIds *);
void dvm_migration_ids_release(DVM_MigrationIds *);

/* EN: Assign one never-reused guest PID, or return zero at exhaustion.
 * RU: Назначить один неповторяющийся гостевой PID либо вернуть ноль при исчерпании. */
int dvm_migration_ids_next(DVM_MigrationIds *);

/* EN: Read the last issued identity without modifying the borrowed counter.
 * RU: Прочитать последнее имя без изменения заимствованного счётчика. */
int dvm_migration_ids_last(DVM_MigrationIds *);

/* EN: Return the stable guest identity of a live borrowed resident.
 * RU: Вернуть устойчивую гостевую идентичность заимствованного резидента. */
int dvm_process_guest_pid(const struct Prog *);

/* EN: Read the source runtime's last native PID for an initial capture.
 * RU: Прочитать последний нативный PID источника для первого снимка. */
int dvm_runtime_last_pid(void);
#endif
