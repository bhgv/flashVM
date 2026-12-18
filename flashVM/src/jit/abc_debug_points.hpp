/* Copyright (c) 2026 bhgv
 * EN: Share the validated ABC point encoder with the worker debugger.
 * RU: Использовать проверенную запись точек ABC также в отладчике потоков.
 */
#ifndef FVM_ABC_DEBUG_POINTS_HPP
#define FVM_ABC_DEBUG_POINTS_HPP

#include "mode_state.hpp"

/* EN: Change a native point table without retaining any values from the VM.
 * RU: Изменить нативную таблицу точек без удержания значений из VM. */
FVM_Result fvm_debug_abc_points_put(FVM_Context *, FVM_AbcDebugPoints &, const char *path,
    unsigned long line, int enabled, const char *expression, size_t size);

#endif
