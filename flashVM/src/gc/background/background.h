/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-side access to automatic collection and native wakeups.
 * RU: Доступ владельца к автоматическому GC и сигналам фоновых потоков.
 */
#ifndef FVM_BACKGROUND_GC_H
#define FVM_BACKGROUND_GC_H /* Private C entry points for the VM and players. */
#include "flashvm/flashvm.h"

#define FVM_GC_CAPTURE_ROW_LIMIT 128U     /* Heap rows considered per owner turn. */
#define FVM_GC_CAPTURE_ENTRY_LIMIT 2048U  /* Variable-sized entries copied per owner turn. */
#define FVM_GC_EXACT_TAIL_LIMIT 128U     /* Newborn objects appended at exact publication. */

#ifdef __cplusplus
extern "C" {
#endif


/* [GC:] EN: Elapsed wall time spent in one phase on the owner thread.
 * RU: Реальное время выполнения одной фазы в потоке владельца. */
typedef struct FVM_GCPhaseTime
{
    double total_ms; /* Sum over measured owner turns. */
    double max_ms;   /* Longest measured turn in this phase. */
} FVM_GCPhaseTime;


/* [GC:] EN: Context-local publication counters. Detached counts describe
 * objects removed from this heap before asynchronous physical release.
 * RU: Счётчики публикации контекста. detached считает объекты, уже исключённые
 * из кучи перед фоновым освобождением памяти. */
typedef struct FVM_GCBackgroundStats
{
    unsigned long submitted;  /* Snapshots queued for native tracing. */
    unsigned long completed;  /* Snapshot results committed by this owner. */
    unsigned long exact;      /* Exact results installed without owner-side marking. */
    unsigned long manual_traces; /* Complete explicit snapshots traced on the worker. */
    unsigned long manual_exact;  /* Explicit results installed without owner-side marking. */
    unsigned long detached;   /* Objects handed to the native retirement queue. */
    unsigned long released;   /* Physical object frees across the attached runtime. */
    unsigned long versioned_roots; /* Published root versions, with no owner traversal of their values. */
    unsigned long versioned_edges; /* Published heap versions, with no owner traversal of their values. */
    unsigned long reused_versions; /* Unchanged versions skipped in owner validation. */
    unsigned long validation_passes; /* Background results that needed a current-heap mark. */
    unsigned long omitted_rows; /* Wide rows deferred to current-heap validation. */
    FVM_GCPhaseTime capture;   /* Owner time preparing and submitting graph slices. */
    FVM_GCPhaseTime commit;    /* Owner time accepting a completed job. */
    unsigned int workers;     /* Runtime lanes attached to this context. */
    int pending;             /* A snapshot is being captured or awaited. */
} FVM_GCBackgroundStats;


/* [GC:] EN: Advance automatic GC at a rooted safe point of context. Optional
 * more becomes nonzero if another owner turn can continue snapshot capture.
 * A quiet host turn admits even one possible reference loss.
 * Completed workers notify separately. Return the finalization status, if any.
 * RU: Продвинуть автоматический GC в безопасной точке context. Необязательный
 * more получает ненулевое значение, если владелец может продолжить копирование.
 * Свободный проход хоста принимает даже одну возможную потерю ссылки.
 * Завершение потока будит отдельно. Вернуть статус финализации, если она была. */
FVM_Result fvm_gc_background_step(FVM_Context *context, int *more);


/* [GC:] EN: Report whether the owner has no pending or due GC work before an allocation-free region.
 * RU: Проверить отсутствие ожидающей или назревшей работы GC перед участком без выделений памяти. */
int fvm_gc_background_idle(FVM_Context *context);


/* [GC:] EN: Set a nonblocking, native-only wake on a newly prepared context.
 * Borrow state until context teardown cancels any in-flight wake.
 * RU: Установить неблокирующий нативный сигнал у нового context. Заимствовать
 * state до отмены сигнала при уничтожении контекста. */
void fvm_gc_background_notify(FVM_Context *context, void (*wake)(void *), void *state);


/* [GC:] EN: Allow an event-driven context with a worker wake to defer
 * revalidation after callbacks. Call on the VM owner before starting playback.
 * RU: Разрешить контексту с сигналом пробуждения отложить проверку после
 * колбэков. Вызывать у владельца до запуска воспроизведения. */
void fvm_gc_background_defer_remarks(FVM_Context *context);


/* [GC:] EN: Read copied counters on the owner. A null context returns zeros.
 * RU: Прочитать счётчики у владельца. При нулевом context вернуть нули. */
void fvm_gc_background_stats(const FVM_Context *context, FVM_GCBackgroundStats *out);

#ifdef __cplusplus
}
#endif
#endif
