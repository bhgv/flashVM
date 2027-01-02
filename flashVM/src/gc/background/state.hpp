/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep the planning cursor and wake lifetime on the context owner.
 * RU: Состояние подготовки снимка и сигнала принадлежит владельцу контекста.
 */
#ifndef FVM_GC_BACKGROUND_STATE_HPP
#define FVM_GC_BACKGROUND_STATE_HPP /* Private per-context state. */
#include "background.h"
#include "../common/reference_pages.hpp"
#include "../../details/vector.hpp"

struct FVM_GCGraph;
struct FVM_GCRetirement;
struct FVM_GCWorkers;


/* [GC:] EN: Each context owns at most one scheduled or partially copied graph.
 * RU: У контекста не более одного графа в работе или на этапе копирования. */
struct FVM_GCBackground
{
    FVM_GCGraph *graph;           /* Detached job handle or owner-local draft. */
    FVM_GCRetirement *retirement; /* Detached storage awaiting a nonblocking enqueue. */
    FVM_GCReferencePages pins;   /* [GC:] Roots maintained by zero-to-one and one-to-zero transitions. */
    const void *frame;            /* Owner-only: activation still certifying this captured graph. */
    FVM_GCWorkers *workers;       /* Borrowed from the runtime through context teardown. */
    void (*wake)(void *);         /* Native wake copied into each submitted job. */
    void *wake_state;             /* Borrowed until cancellation or publication. */
    unsigned long loss_debt;       /* Owner-side possible loss of object or traced-string roots or edges. */
    unsigned remark_depth;        /* Callback verification requested for a subsequent capture. */
    fvm_detail::vector<size_t> remark_slots; /* Original unresolved heap slots, stable until commit. */
    bool retry_requested;        /* A failed automatic snapshot still needs work. */
    bool input;                  /* Native input is invoking guest code on this owner. */
    bool defer_remarks;           /* Event-driven owner can return between callback and verification. */
    FVM_GCBackgroundStats stats; /* Counters touched only by the owner. */


    /* [GC:] EN: Start without worker admission, pending work or a host wake.
     * RU: Начать без допуска к потокам, заданий и сигнала хоста. */
    FVM_GCBackground() : graph(0), retirement(0), frame(0), workers(0), wake(0), wake_state(0),
        loss_debt(0), remark_depth(0), retry_requested(false), input(false), defer_remarks(false), stats()
    {
    }
};


/* [GC:] EN: Invalidate context's draft/result before compacting or deleting its
 * heap. A running job may finish privately after this call returns.
 * RU: Отменить черновик или результат context перед уплотнением или удалением
 * кучи. Выполняемая задача может закончить работу отдельно. */
void fvm_gc_background_cancel(FVM_Context *context);


/* [GC:] EN: On context teardown, cancel the wake and dispose of any batch still
 * owned by context. Accepted batches are drained by the runtime.
 * RU: При завершении context отменить сигнал и освободить ещё локальный пакет.
 * Уже принятые пакеты освобождают потоки среды. */
void fvm_gc_background_shutdown(FVM_Context *context);
#endif
