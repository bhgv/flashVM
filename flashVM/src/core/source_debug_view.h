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

typedef struct FVM_DebugSourceData FVM_DebugSourceData; /* Native image data, no VM pointers. */

/* EN: Retain the owner's image data, or return NULL for a movie without SWD.
 * RU: Удержать данные образа у владельца, вернуть NULL для ролика без SWD. */
FVM_DebugSourceData *fvm_debug_retain_sources(const FVM_Context *);

/* EN: Release a retained image reference on any thread.
 * RU: Снять удержание образа в любом потоке. */
void fvm_debug_release_sources(FVM_DebugSourceData *);

/* EN: Install data on an idle context's owner before executing bytecode.
 * Each context receives independent source stepping state.
 * RU: Установить данные у владельца бездействующего контекста до исполнения.
 * Каждый контекст получает независимое состояние шага по исходнику. */
FVM_Result fvm_debug_install_sources(FVM_Context *, FVM_DebugSourceData *);

/* A borrowed label is valid for this visit. A zero return ends the visit.
 * basename_unique indicates whether the label's last path component is unique
 * in the attached symbol bundle, including modules without breakpoints. */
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
