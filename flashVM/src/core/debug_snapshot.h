/* Copyright (c) 2026 bhgv
 * EN: Native stop snapshots shared by local and remote AVM1 adapters.
 * RU: Нативные снимки остановок для локального и удалённого адаптеров AVM1.
 */
#ifndef FVM_DEBUG_SNAPSHOT_H
#define FVM_DEBUG_SNAPSHOT_H
#include "flashvm/debug.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_DEBUG_FUNCTION_MAX 127U /* Maximum command function-name bytes. */
#define FVM_DEBUG_SOURCE_MAX 256U /* Maximum UTF-8 bytes in a source command or location. */
#define FVM_DEBUG_POINTS_MAX 896U /* Maximum bytes for source-point rows in .state. */
#define FVM_DEBUG_SNAPSHOT_MAX 3328U /* Leaves room for the base sample in the 4096-byte .state. */
#define FVM_DEBUG_FRAMES_MAX 4U /* Innermost frames included in .state. */
#define FVM_DEBUG_LOCALS_MAX 4U /* Copied raw locals per visible frame. */

/* EN: Copy only bounded text and the stop identity across owners.
 * RU: Передавать между владельцами только ограниченный текст и номер остановки. */
typedef struct FVM_DebugSnapshot
{
    int stopped;         /* An activation remains held by its owning VM. */
    unsigned long stop;  /* Stop ID assigned by the caller before capture. */
    size_t length;       /* Valid byte count in snapshot. */
    char snapshot[FVM_DEBUG_SNAPSHOT_MAX]; /* Copied diagnostic rows. */
} FVM_DebugSnapshot;


/* EN: Capture a bounded frame and Watch snapshot for point on context's thread.
 * RU: Скопировать кадры и Watch для point в потоке владельца context. */
int fvm_debug_capture_snapshot(FVM_DebugSnapshot *, FVM_Context *, const FVM_DebugBreakpoint *);


/* EN: Copy enabled source coordinates into bytes within capacity.
 * RU: Скопировать активные точки исходника в bytes в пределах capacity. */
size_t fvm_debug_snapshot_points(FVM_Context *, char *bytes, size_t capacity);


/* EN: Append raw frame roots and owned data edges while context is stopped.
 * RU: Дописать корни кадров и связи собственных данных на остановке context. */
void fvm_debug_capture_watch(FVM_DebugSnapshot *, FVM_Context *, size_t frames);


/* EN: Copy complete snapshot rows within capacity, returning the bytes copied.
 * RU: Скопировать целые строки в пределах capacity и вернуть число байтов. */
size_t fvm_debug_snapshot_text(const FVM_DebugSnapshot *, char *bytes, size_t capacity);


/* EN: Borrow the existing rooted display target during a stop in context.
 * RU: Заимствовать существующую цель с корнем на остановке в context. */
int fvm_debug_snapshot_target(FVM_Context *, FVM_Value *out);

/* [GC:] EN: Borrow the rooted explicit return operand during this stop.
 * RU: Заимствовать удерживаемый результат явного возврата во время остановки. */
int fvm_debug_snapshot_return(FVM_Context *, FVM_Value *);

#ifdef __cplusplus
}
#endif

#endif
