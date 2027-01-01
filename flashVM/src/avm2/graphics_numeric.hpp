/* Copyright (c) 2027 bhgv
 * EN: Shared AS3 Graphics signatures for the ordinary and register callers.
 * RU: Общие сигнатуры Graphics AS3 для обычного и регистрового вызова.
 */
#ifndef FVM_AVM2_GRAPHICS_NUMERIC_HPP
#define FVM_AVM2_GRAPHICS_NUMERIC_HPP
#include "graphics_numeric.h"
#include "../standard/movieclip_pen.hpp"

namespace fvm_avm2
{


/* EN: Select the numeric entry for key, actual count and SWF version, or None.
 * RU: Выбрать числовой вход по имени key, числу аргументов count и версии SWF либо вернуть None. */
fvm_pen::Operation graphics_operation(const FVM_Value &key, size_t count, unsigned int version);


/* [GC:] EN: Normalize count raw arguments in a zero-filled values array for
 * op. Check clip bindings last. A refusal has no guest-visible effects.
 * RU: Нормализовать count чисел для op в изначально нулевом массиве values.
 * В конце проверить привязки clip. Отказ не виден скрипту. */
bool prepare_graphics(const FVM_Object &clip, fvm_pen::Operation op, size_t count,
                      double (&values)[FVM_GRAPHICS_NUMERIC_SLOTS]);


/* [GC:] EN: Issue one prepared op on a rooted clip. Pass a..h in signature
 * order. Return the native status of the void call. Never retry after entry.
 * RU: Выполнить подготовленную op на удерживаемом клипе. Передать a..h в
 * порядке сигнатуры. Вернуть статус операции void. После входа не повторять. */
FVM_Result numeric_graphics(FVM_Object &clip, fvm_pen::Operation op, double a, double b,
                            double c, double d, double e, double f, double g, double h);
}
#endif
