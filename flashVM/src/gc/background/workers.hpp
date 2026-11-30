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
 * read the result only after ready returns true. Uses only queue metadata lock.
 * RU: Опубликовать граф. Владелец хранит handle и читает результат после ready.
 * Блокировка защищает только метаданные очереди. */
void fvm_gc_workers_submit(FVM_GCWorkers *workers, FVM_GCGraph *graph);


/* [GC:] EN: Check whether graph has been returned to its owner. No thread join.
 * RU: Проверить, возвращён ли graph владельцу. Ожидания потока нет. */
bool fvm_gc_workers_ready(FVM_GCWorkers *workers, const FVM_GCGraph *graph);


/* [GC:] EN: Cancel the submitted graph and its borrowed wake. Dispose of the
 * result here if complete, otherwise the worker will dispose of its copy.
 * RU: Отменить отправленный граф и его сигнал. Готовый результат удалить
 * здесь, иначе копию удалит поток. */
void fvm_gc_workers_cancel(FVM_GCWorkers *workers, FVM_GCGraph *graph);


/* [GC:] EN: Transfer all of batch to the retirement queue without allocation.
 * RU: Передать batch целиком очереди освобождения без выделения памяти. */
void fvm_gc_workers_retire(FVM_GCWorkers *workers, FVM_GCRetirement *batch);


/* [GC:] EN: Read the runtime's completed physical object frees under its lock.
 * RU: Прочитать число завершённых освобождений объектов среды под мьютексом. */
unsigned long fvm_gc_workers_released(FVM_GCWorkers *workers);
#endif
