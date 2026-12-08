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

/* A borrowed label is valid for this visit. A zero return ends the visit.
 * basename_unique indicates whether the label's last path component is unique
 * in the attached symbol bundle, including modules without breakpoints. */
typedef int (*FVM_SourcePointVisitor)(void *state, const char *label, unsigned long line,
                                      int basename_unique, const char *expression);

/* Visit each enabled module/line once, stopping on a zero callback result.
 * Return one if the complete set was visited. No files are opened. */
int fvm_debug_visit_source_points(const FVM_Context *, FVM_SourcePointVisitor, void *);

#ifdef __cplusplus
}
#endif
#endif
