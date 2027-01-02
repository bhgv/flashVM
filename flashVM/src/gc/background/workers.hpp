/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publication API for the runtime's two native GC queues.
 * RU: Публикация заданий в две нативные очереди GC среды выполнения.
 */
#ifndef FVM_GC_BACKGROUND_WORKERS_HPP
#define FVM_GC_BACKGROUND_WORKERS_HPP /* Internal background scheduler. */
#include "work.hpp"

struct FVM_GCWorkers;


/* [GC:] EN: Return runtime's borrowed worker lanes, starting them on first use.
 * Null means allocation or thread startup failed. Runtime outlives contexts.
 * RU: Вернуть заимствованные потоки runtime, запустив их при первом обращении.
 * Ноль при ошибке выделения или запуска. Runtime живёт дольше контекстов. */
FVM_GCWorkers *fvm_gc_runtime_workers(FVM_Runtime *runtime);


/* [GC:] EN: Close both queues, drain accepted storage and join. All contexts
 * must first cancel or collect their graph results. Null is accepted.
 * RU: Закрыть обе очереди, освободить принятые пакеты и дождаться потоков.
 * Контексты заранее отменяют или принимают свои графы. Допускается ноль. */
void fvm_gc_workers_destroy(FVM_GCWorkers *workers);


/* [GC:] EN: Publish a complete graph. The owner keeps its handle and may
 * read the result only after ready returns true. Return false on queue contention.
 * RU: Опубликовать граф. Владелец хранит handle и читает результат после ready.
 * Вернуть false, если очередь занята. */
bool fvm_gc_workers_submit(FVM_GCWorkers *workers, FVM_GCGraph *graph);


/* [GC:] EN: Queue an explicit complete snapshot and await its trace receipt.
 * RU: Передать полный ручной снимок и дождаться сигнала об обходе. */
void fvm_gc_workers_trace_wait(FVM_GCWorkers *workers, FVM_GCGraph *graph);


/* [GC:] EN: Poll graph without waiting. Return zero while tracing, one for a
 * published result, or minus one if the caller should retry after contention.
 * RU: Проверить graph без ожидания. Ноль во время обхода, единица для готового
 * результата, минус один, если очередь занята и нужно повторить попытку. */
int fvm_gc_workers_ready(FVM_GCWorkers *workers, const FVM_GCGraph *graph);


/* [GC:] EN: Transfer a draft or submitted graph to the trace lane for
 * disposal, revoking its borrowed wake under the queue lock. Does not
 * allocate or wait for traversal. The caller must not access graph again.
 * RU: Передать черновик или отправленный graph потоку обхода для удаления,
 * отозвав сигнал под мьютексом очереди. Без выделения и ожидания обхода.
 * Вызывающий больше не обращается к graph. */
void fvm_gc_workers_cancel(FVM_GCWorkers *workers, FVM_GCGraph *graph);


/* [GC:] EN: Try to transfer batch without waiting or allocating. On false the
 * owner retains the batch and must retry or dispose of it at shutdown.
 * RU: Попытаться передать batch без ожидания и выделений. При false пакет
 * остаётся у владельца до повторной попытки или завершения контекста. */
bool fvm_gc_workers_retire(FVM_GCWorkers *workers, FVM_GCRetirement *batch);


/* [GC:] EN: Transfer prior (optional) and batch, then wait for this batch's
 * physical release. Only an explicit caller or context teardown may wait.
 * RU: Передать prior (если есть) и batch, дождаться физического освобождения
 * этого пакета. Ожидает только явный вызов или завершение контекста. */
void fvm_gc_workers_retire_wait(FVM_GCWorkers *workers, FVM_GCRetirement *prior,
    FVM_GCRetirement *batch);


/* [GC:] EN: Read the runtime's completed physical object frees under its lock.
 * RU: Прочитать число завершённых освобождений объектов среды под мьютексом. */
unsigned long fvm_gc_workers_released(FVM_GCWorkers *workers);
#endif
