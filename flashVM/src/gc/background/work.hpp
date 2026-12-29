/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native work items after ownership is handed off by a heap owner.
 * RU: Нативные задания после передачи владения от потока кучи.
 */
#ifndef FVM_GC_BACKGROUND_WORK_HPP
#define FVM_GC_BACKGROUND_WORK_HPP /* Private trace and retirement messages. */
#include "../common/string_ranges.hpp"
#include "flashvm/flashvm.h"


/* [GC:] EN: Copied object graph using heap-slot indices. The worker receives
 * no addresses of context objects, stacks, strings or resources.
 * RU: Копия графа с номерами записей кучи. У потока нет адресов объектов
 * контекста, стека, строк или ресурсов. */
struct FVM_GCGraph
{
    fvm_detail::vector<size_t> ends;         /* Exclusive edge ends per captured slot. */
    fvm_detail::vector<size_t> edges;        /* Contiguous adjacency lists. */
    fvm_detail::vector<size_t> roots;        /* Copied root indices. */
    fvm_detail::vector<size_t> candidates;   /* Unmarked slots in heap order for owner validation. */
    FVM_StringGCRanges ranges;             /* [GC:] Numeric offsets sorted by the tracing worker. */
    size_t count;                           /* Stable prefix until cancellation or commit. */
    size_t string_count;                    /* [GC:] Traced descriptor prefix at capture start. */
    unsigned long debt;                     /* Allocation debt at capture start. */
    FVM_GCGraph *next;                       /* Queue linkage under the worker mutex. */
    void (*wake)(void *);                     /* Native-only callback, borrowed until cancel. */
    void *wake_state;                        /* Callback state valid under the worker mutex. */
    bool submitted;                         /* Owner-only: job is registered with the workers. */
    bool done;                              /* Result published under the worker mutex. */
    bool abandoned;                         /* Worker owns disposal if canceled before done. */
    FVM_Result result;                       /* Completion status committed with the candidates. */


    /* [GC:] EN: Start an empty draft for the given prefix and allocation debt.
     * RU: Начать пустой снимок заданного префикса и долга выделений. */
    FVM_GCGraph(size_t count, size_t strings, unsigned long debt)
        : count(count), string_count(strings), debt(debt), next(0), wake(0), wake_state(0), submitted(false),
          done(false), abandoned(false), result(FVM_OK)
    {
    }
};


/* [GC:] EN: Detached shells and string buffers. Owner releases native resources
 * and unlinks all entries before transferring this batch.
 * RU: Отсоединённые оболочки и буферы строк. Владелец освобождает нативные
 * ресурсы и исключает все записи до передачи пакета. */
struct FVM_GCRetirement
{
    fvm_detail::vector<FVM_Object *> objects; /* Shells with no further VM callbacks. */
    fvm_detail::vector<char *> strings;       /* Buffers no longer in the context arena. */
    FVM_GCRetirement *next;                  /* Queue linkage under the worker mutex. */


    /* [GC:] EN: Start an unlinked, empty retirement batch.
     * RU: Создать пустой пакет освобождения вне очереди. */
    FVM_GCRetirement() : next(0)
    {
    }
};


/* [GC:] EN: Trace the submitted graph and publish the ordered candidate slots.
 * No VM objects are accessed. Allocation failure sets graph.result.
 * RU: Обойти переданный граф и записать упорядоченные номера кандидатов. Доступа
 * к объектам VM нет. Ошибка выделения записывается в graph.result. */
void fvm_gc_trace_snapshot(FVM_GCGraph &graph);


/* [GC:] EN: Free all allocations in the detached batch, then delete it.
 * RU: Освободить память из отсоединённого пакета, затем удалить пакет. */
void fvm_gc_free_retirement(FVM_GCRetirement *batch);
#endif
