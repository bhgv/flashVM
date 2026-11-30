/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-side mark, finalization and unlinking.
 * RU: Маркировка, финализация и исключение записей у владельца.
 */
#ifndef FVM_GC_MARK_SWEEP_COLLECT_HPP
#define FVM_GC_MARK_SWEEP_COLLECT_HPP /* Private owner-side collection. */
#include "flashvm/flashvm.h"

struct FVM_GCGraph;
struct FVM_GCRetirement;


/* [GC:] EN: Run a collection at a rooted safe point of context. Without graph,
 * mark the live heap and release it synchronously. With graph, revalidate its
 * candidates and append freed shells and strings to a reserved retirement batch.
 * Optional reclaimed receives the number of unlinked objects. All callbacks run
 * on the context owner. No worker holds the graph or the batch on entry.
 * RU: Выполнить сборку в безопасной точке context. Без graph обойти живую
 * кучу и освободить память синхронно. С graph перепроверить кандидатов и
 * добавить отсоединённые объекты и строки в пакет освобождения. Необязательный
 * reclaimed получает число исключённых объектов. Все колбэки идут у владельца.
 * При входе граф и пакет принадлежат вызывающему. */
FVM_Result fvm_gc_run(FVM_Context *context, const FVM_GCGraph *graph, FVM_GCRetirement *retired,
    unsigned long *reclaimed);
#endif
