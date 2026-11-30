/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep the planning cursor and wake lifetime on the context owner.
 * RU: Состояние подготовки снимка и сигнала принадлежит владельцу контекста.
 */
#ifndef FVM_GC_BACKGROUND_STATE_HPP
#define FVM_GC_BACKGROUND_STATE_HPP /* Private per-context state. */
#include "background.h"

struct FVM_GCGraph;
struct FVM_GCWorkers;


/* [GC:] EN: Each context owns at most one scheduled or partially copied graph.
 * RU: У контекста не более одного графа в работе или на этапе копирования. */
struct FVM_GCBackground
{
    FVM_GCGraph *graph;           /* Detached job handle or owner-local draft. */
    FVM_GCWorkers *workers;       /* Borrowed from the runtime through context teardown. */
    void (*wake)(void *);         /* Native wake copied into each submitted job. */
    void *wake_state;             /* Borrowed until cancellation or publication. */
    FVM_GCBackgroundStats stats; /* Counters touched only by the owner. */


    /* [GC:] EN: Start without worker admission, pending work or a host wake.
     * RU: Начать без допуска к потокам, заданий и сигнала хоста. */
    FVM_GCBackground() : graph(0), workers(0), wake(0), wake_state(0), stats()
    {
    }
};


/* [GC:] EN: Invalidate context's draft/result before compacting or deleting its
 * heap. A running job may finish privately after this call returns.
 * RU: Отменить черновик или результат context перед уплотнением или удалением
 * кучи. Выполняемая задача может закончить работу отдельно. */
void fvm_gc_background_cancel(FVM_Context *context);
#endif
