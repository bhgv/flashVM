/* Copyright (c) 2026 bhgv
 * EN: Publish conservative pointer bounds for an authored desktop subtree.
 * RU: Публиковать гарантированные границы ввода поддерева рабочего стола.
 */
#ifndef FVM_AVM2_POINTER_BOUNDS_H
#define FVM_AVM2_POINTER_BOUNDS_H
#include "flashvm/value.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* EN: Set the inclusive local edges left, top, right, bottom of a rooted
 * clip's interactive subtree. Pass NULL to restore unbounded traversal. The
 * paired owner updates the rectangle when its layout or overflow changes.
 * RU: Задать включительные локальные границы интерактивного поддерева
 * удерживаемого клипа. NULL возвращает обход без ограничения. Парный
 * владелец обновляет прямоугольник при изменении раскладки или выступов. */
FVM_Result fvm_avm2_set_pointer_bounds(FVM_Context *, FVM_Object *, const FVM_Value *edges);

#ifdef __cplusplus
}
#endif
#endif
