/* Copyright (c) 2027 bhgv
 * EN: Shared AVM2 and FRE bitmap color operation on checked arguments.
 * RU: Общая цветовая операция AVM2 и FRE с проверенными аргументами.
 */
#ifndef FVM_AVM2_BITMAP_COLOR_HPP
#define FVM_AVM2_BITMAP_COLOR_HPP
#include "../core/execution_work_scope.hpp"

namespace fvm_avm2
{
/* [GC:] EN: Borrow a rooted bitmap and transform with four copied rectangle
 * values. Charge work before painting. Publish updates via the bitmap owner.
 * RU: Заимствовать удерживаемые растр и преобразование, получить копию
 * прямоугольника. До изменения учесть работу. Обновить через владельца. */
FVM_Result transform_color_region(FVM_ExecutionWorkScope &work, FVM_Object &bitmap,
                                  const double *geometry, FVM_Object &transform);
}
#endif
