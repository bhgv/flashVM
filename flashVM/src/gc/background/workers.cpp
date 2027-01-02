/* Copyright (c) 2026 bhgv
 * [GC:] EN: Persistent tracing and retirement lanes, with FIFO publication.
 * RU: Постоянные потоки обхода и освобождения, публикация в порядке очереди.
 */
#include "workers.hpp"
#include "../../core/runtime.hpp"
#include "channel_sync.h"
#include "thread_port.h"


/* [GC:] EN: The condition protects exchange of jobs, flags and wake states.
 * Expensive tracing and physical deallocation run outside the mutex.
 * RU: Условная переменная защищает обмен заданиями, флаги и состояние сигналов.
 * Обход графа и физическое освобождение идут вне мьютекса. */
struct FVM_GCWorkers
{
    FVM_PortSync *sync;             /* Owned queue metadata lock and condition. */
    FVM_PortThread *trace;          /* Owned native tracing thread. */
    FVM_PortThread *retire;         /* Owned native deallocation thread. */
    FVM_GCGraph *graph_head;        /* First copied graph awaiting classification. */
    FVM_GCGraph *graph_tail;        /* Last graph on the trace queue. */
    FVM_GCRetirement *retire_head;  /* First detached batch awaiting deallocation. */
    FVM_GCRetirement *retire_tail;  /* Last batch on the retirement queue. */
    unsigned long released;        /* Physical object frees published by retirement. */
    bool closing;                  /* Workers exit after all queued jobs are drained. */
};


/* [GC:] EN: Classify copied graphs until workers closes. Borrow its queues
 * through join. Only the borrowed native wake runs under the metadata lock.
 * RU: Обходить копии до закрытия workers. Очереди заимствуются до join.
 * Под мьютексом вызывается только неблокирующий нативный сигнал. */
static void run_trace(void *argument)
{
    FVM_GCWorkers *workers = static_cast<FVM_GCWorkers *>(argument);
    for (;;)
    {
        fvm_port_sync_lock(workers->sync);
        while (!workers->closing && !workers->graph_head)
        {
            fvm_port_sync_wait(workers->sync);
        }
        FVM_GCGraph *graph = workers->graph_head;
        if (!graph)
        {
            fvm_port_sync_unlock(workers->sync);
            return;
        }
        workers->graph_head = graph->next;
        graph->next = 0;
        if (!workers->graph_head)
        {
            workers->graph_tail = 0;
        }
        const bool canceled = graph->abandoned;
        fvm_port_sync_unlock(workers->sync);
        if (!canceled)
        {
            fvm_gc_trace_snapshot(*graph);
        }
        fvm_port_sync_lock(workers->sync);
        const bool discard = graph->abandoned;
        if (!discard)
        {
            graph->done = true;
            if (graph->full)
            {
                fvm_port_sync_signal_all(workers->sync);
            }
            if (graph->wake)
            {
                graph->wake(graph->wake_state);
            }
        }
        fvm_port_sync_unlock(workers->sync);
        if (discard)
        {
            delete graph;
        }
    }
}


/* [GC:] EN: Free detached batches, including during runtime shutdown. Borrow
 * only workers, which remains valid through join.
 * RU: Освободить отсоединённые пакеты, в том числе при завершении runtime.
 * Заимствовать workers до окончания join. */
static void run_retirement(void *argument)
{
    FVM_GCWorkers *workers = static_cast<FVM_GCWorkers *>(argument);
    for (;;)
    {
        fvm_port_sync_lock(workers->sync);
        while (!workers->closing && !workers->retire_head)
        {
            fvm_port_sync_wait(workers->sync);
        }
        FVM_GCRetirement *batch = workers->retire_head;
        if (!batch)
        {
            fvm_port_sync_unlock(workers->sync);
            return;
        }
        workers->retire_head = batch->next;
        if (!workers->retire_head)
        {
            workers->retire_tail = 0;
        }
        const unsigned long count = static_cast<unsigned long>(batch->objects.size());
        bool *completion = batch->completion;
        fvm_port_sync_unlock(workers->sync);
        fvm_gc_free_retirement(batch);
        fvm_port_sync_lock(workers->sync);
        workers->released += count;
        if (completion)
        {
            *completion = true;
            fvm_port_sync_signal_all(workers->sync);
        }
        fvm_port_sync_unlock(workers->sync);
    }
}


/* [GC:] EN: Create both lanes or unwind partial startup before publication.
 * RU: Создать оба потока либо откатить частичный запуск до публикации. */
static FVM_GCWorkers *start_workers()
{
    FVM_GCWorkers *workers = new (std::nothrow) FVM_GCWorkers();
    if (!workers)
    {
        return 0;
    }
    workers->sync = fvm_port_sync_create();
    if (workers->sync)
    {
        workers->trace = fvm_port_thread_start(run_trace, workers);
        if (workers->trace)
        {
            workers->retire = fvm_port_thread_start(run_retirement, workers);
            if (workers->retire)
            {
                return workers;
            }
        }
    }
    fvm_gc_workers_destroy(workers);
    return 0;
}


/* [GC:] EN/RU: See workers.hpp. / См. workers.hpp. */
FVM_GCWorkers *fvm_gc_runtime_workers(FVM_Runtime *runtime)
{
    fvm_port_registry_lock();
    FVM_GCWorkers *workers = runtime->gc_workers;
    fvm_port_registry_unlock();
    if (workers)
    {
        return workers;
    }
    FVM_GCWorkers *draft = start_workers();
    fvm_port_registry_lock();
    if (runtime->gc_workers)
    {
        workers = runtime->gc_workers;
    }
    else
    {
        runtime->gc_workers = workers = draft;
        draft = 0;
    }
    fvm_port_registry_unlock();
    fvm_gc_workers_destroy(draft);
    return workers;
}


/* [GC:] EN/RU: See workers.hpp. / См. workers.hpp. */
void fvm_gc_workers_destroy(FVM_GCWorkers *workers)
{
    if (!workers)
    {
        return;
    }
    if (workers->sync)
    {
        fvm_port_sync_lock(workers->sync);
        workers->closing = true;
        fvm_port_sync_signal_all(workers->sync);
        fvm_port_sync_unlock(workers->sync);
        if (workers->trace)
        {
            fvm_port_thread_join(workers->trace);
        }
        if (workers->retire)
        {
            fvm_port_thread_join(workers->retire);
        }
        fvm_port_sync_destroy(workers->sync);
    }
    delete workers;
}


/* [GC:] EN: Append a graph under the queue lock.
 * RU: Добавить граф под мьютексом очереди. */
static void enqueue_graph_locked(FVM_GCWorkers *workers, FVM_GCGraph *graph)
{
    if (workers->graph_tail)
    {
        workers->graph_tail->next = graph;
    }
    else
    {
        workers->graph_head = graph;
    }
    workers->graph_tail = graph;
    graph->submitted = true;
    fvm_port_sync_signal_all(workers->sync);
}


/* [GC:] EN/RU: See workers.hpp. / См. workers.hpp. */
bool fvm_gc_workers_submit(FVM_GCWorkers *workers, FVM_GCGraph *graph)
{
    if (!fvm_port_sync_try_lock(workers->sync))
    {
        return false;
    }
    enqueue_graph_locked(workers, graph);
    fvm_port_sync_unlock(workers->sync);
    return true;
}


/* [GC:] EN/RU: See workers.hpp. / См. workers.hpp. */
void fvm_gc_workers_trace_wait(FVM_GCWorkers *workers, FVM_GCGraph *graph)
{
    fvm_port_sync_lock(workers->sync);
    enqueue_graph_locked(workers, graph);
    while (!graph->done)
    {
        fvm_port_sync_wait(workers->sync);
    }
    fvm_port_sync_unlock(workers->sync);
}


/* [GC:] EN/RU: See workers.hpp. / См. workers.hpp. */
int fvm_gc_workers_ready(FVM_GCWorkers *workers, const FVM_GCGraph *graph)
{
    if (!fvm_port_sync_try_lock(workers->sync))
    {
        return -1;
    }
    const bool ready = graph->done;
    fvm_port_sync_unlock(workers->sync);
    return ready;
}


/* [GC:] EN/RU: See workers.hpp. / См. workers.hpp. */
void fvm_gc_workers_cancel(FVM_GCWorkers *workers, FVM_GCGraph *graph)
{
    fvm_port_sync_lock(workers->sync);
    const bool needs_queue = !graph->submitted || graph->done;
    graph->abandoned = true;
    graph->wake = 0;
    graph->wake_state = 0;
    if (needs_queue)
    {
        /* [GC:] EN: A draft or completed result no longer has a worker.
         * Reuse its intrusive queue link; the trace lane skips traversal
         * and destroys only the snapshot, never the borrowed heap handles.
         * RU: У черновика или готового результата больше нет потока.
         * Повторно использовать звено очереди: поток пропустит обход
         * и удалит только снимок, а не заимствованные объекты. */
        enqueue_graph_locked(workers, graph);
    }
    fvm_port_sync_unlock(workers->sync);
}


/* [GC:] EN: Append while the caller owns the queue mutex.
 * RU: Добавить пакет под мьютексом очереди. */
static void enqueue_retirement_locked(FVM_GCWorkers *workers, FVM_GCRetirement *batch)
{
    if (workers->retire_tail)
    {
        workers->retire_tail->next = batch;
    }
    else
    {
        workers->retire_head = batch;
    }
    workers->retire_tail = batch;
}


/* [GC:] EN/RU: See workers.hpp. / См. workers.hpp. */
bool fvm_gc_workers_retire(FVM_GCWorkers *workers, FVM_GCRetirement *batch)
{
    if (!fvm_port_sync_try_lock(workers->sync))
    {
        return false;
    }
    enqueue_retirement_locked(workers, batch);
    fvm_port_sync_signal_all(workers->sync);
    fvm_port_sync_unlock(workers->sync);
    return true;
}


/* [GC:] EN/RU: See workers.hpp. / См. workers.hpp. */
void fvm_gc_workers_retire_wait(FVM_GCWorkers *workers, FVM_GCRetirement *prior,
    FVM_GCRetirement *batch)
{
    bool complete = false;
    fvm_port_sync_lock(workers->sync);
    if (prior)
    {
        enqueue_retirement_locked(workers, prior);
    }
    batch->completion = &complete;
    enqueue_retirement_locked(workers, batch);
    fvm_port_sync_signal_all(workers->sync);
    while (!complete)
    {
        fvm_port_sync_wait(workers->sync);
    }
    fvm_port_sync_unlock(workers->sync);
}


/* [GC:] EN/RU: See workers.hpp. / См. workers.hpp. */
unsigned long fvm_gc_workers_released(FVM_GCWorkers *workers)
{
    fvm_port_sync_lock(workers->sync);
    unsigned long released = workers->released;
    fvm_port_sync_unlock(workers->sync);
    return released;
}
