/* Copyright (c) 2026 bhgv
 * EN: Inferno-compatible parent-owned completion records for resident children.
 * RU: Записи завершения дочерних резидентов в формате Inferno.
 */
#ifndef DVM_CHILD_WAIT_H
#define DVM_CHILD_WAIT_H
#include "vfs/handle.h"

typedef struct DVM_ChildWait DVM_ChildWait; /* Parent queue, protected by native condition. */
typedef struct DVM_ChildExit DVM_ChildExit; /* One reserve used on normal retirement or discarded on failed spawn. */
struct Prog; /* Borrowed initialized runtime process. */


/* EN: Match the current caller's #p/PID/wait or /prog/PID/wait. Fill an empty
 * handle and return 1, return 0 for an unrelated path, -1 on allocation failure.
 * RU: Сопоставить #p/PID/wait либо /prog/PID/wait своего резидента.
 * Заполнить handle и вернуть 1, для другого пути 0, при ошибке памяти -1. */
int dvm_child_wait_open(struct Prog *caller, const char *path, DVM_VfsHandle *handle);


/* EN: Prepare child's exit record when parent has a wait queue. Both processes
 * are borrowed at spawn; return one on success, zero on reserve failure.
 * RU: Подготовить запись выхода child, когда parent имеет очередь.
 * Процессы заимствуются при spawn; один при успехе, ноль при ошибке. */
int dvm_child_wait_inherit(struct Prog *child, struct Prog *parent);


/* EN: Retire process-owned queue and discard unpublished child reserve.
 * RU: Закрыть очередь процесса и освободить неопубликованный резерв. */
void dvm_child_wait_release(struct Prog *process);


/* EN: Consume the reserved record after native retirement. Copy status text
 * for pid into the parent queue. NULL record is allowed.
 * RU: После нативного завершения положить запись pid с копией статуса.
 * Запись поглощается, NULL допускается. */
void dvm_child_wait_report(DVM_ChildExit *record, int pid, const char *status);
#endif
