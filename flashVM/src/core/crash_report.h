/* Copyright (c) 2026 bhgv
 * EN: Provide private bytecode identity for the stock player's copied reports.
 * RU: Предоставлять тип байткода штатному плееру для сохранённых отчётов.
 */
#ifndef FVM_CORE_CRASH_REPORT_H
#define FVM_CORE_CRASH_REPORT_H
#include "flashvm/flashvm.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Return nonzero for an AVM2 activation in the copied report, innermost first.
 * RU: Вернуть ненулевое значение для кадра AVM2 в сохранённом отчёте, начиная с внутреннего. */
int fvm_crash_frame_is_avm2(const FVM_Context *, size_t index);

#ifdef __cplusplus
}
#endif
#endif
