/* Copyright (c) 2026 bhgv
 * EN: Visit enabled source points on the context owner.
 * RU: Прочитать поставленные точки исходника у владельца контекста.
 */
#ifndef FVM_SOURCE_DEBUG_VIEW_H
#define FVM_SOURCE_DEBUG_VIEW_H
#include "flashvm/source_debug.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_DebugSourceSet FVM_DebugSourceSet; /* Native session catalog, no VM pointers. */

/* EN: Retain the owner's catalog, or return NULL for a context without SWD.
 * RU: Удержать каталог владельца, вернуть NULL для контекста без SWD. */
FVM_DebugSourceSet *fvm_debug_retain_sources(const FVM_Context *);

/* EN: Release a retained image reference on any thread.
 * RU: Снять удержание образа в любом потоке. */
void fvm_debug_release_sources(FVM_DebugSourceSet *);

/* EN: Install data on an idle context's owner before executing bytecode.
 * Each context receives independent source stepping state.
 * RU: Установить данные у владельца бездействующего контекста до исполнения.
 * Каждый контекст получает независимое состояние шага по исходнику. */
FVM_Result fvm_debug_install_sources(FVM_Context *, FVM_DebugSourceSet *);

/* EN: Arm a stop in a caller, or return NOT_FOUND when the current frame has no caller.
 * RU: Запросить остановку в вызывающем кадре либо вернуть NOT_FOUND на верхнем уровне. */
FVM_Result fvm_debug_finish_action(FVM_Context *);

/* EN: Cancel any armed action or source step on the context owner.
 * RU: Отменить ожидающий шаг действия или исходника у владельца контекста. */
void fvm_debug_cancel_step(FVM_Context *);

/* EN: Attach a companion map without replacing the current map of the same SWF.
 * RU: Подключить карту без замены действующей карты того же SWF. */
FVM_Result fvm_debug_add_swd(FVM_Context *, const void *, size_t, const void *, size_t);

/* A borrowed label is valid for this visit. A zero return ends the visit.
 * basename_unique indicates whether the label's last path component is unique
 * in the attached catalog, including modules without breakpoints. */
typedef int (*FVM_SourcePointVisitor)(void *state, const char *label, unsigned long line,
                                      int basename_unique, const char *expression);

/* Visit each enabled module/line once, stopping on a zero callback result.
 * Return one if the complete set was visited. Callbacks run under the point latch
 * and must not re-enter debugger commands. */
int fvm_debug_visit_source_points(const FVM_Context *, FVM_SourcePointVisitor, void *);

#ifdef __cplusplus
}
#endif
#endif
