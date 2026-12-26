/* Copyright (c) 2026 bhgv
 * EN: Expose AS3 gradient selectors and validation to the Graphics binding.
 * RU: Предоставлять параметры и проверку градиентов AS3 для Graphics.
 */
#ifndef FVM_AVM2_GRAPHICS_GRADIENT_HPP
#define FVM_AVM2_GRAPHICS_GRADIENT_HPP
#include "names.hpp"
#include "../standard/gradient.hpp"

namespace fvm_avm2
{


/* EN: Recognize the three gradient option classes.
 * RU: Распознать три класса параметров градиента. */
bool gradient_option_class(GlobalNative id);


/* EN: Return the exact AS3 string from an option class and counted key.
 * RU: Вернуть строку AS3 для данного класса и ключа. */
FVM_Result read_gradient_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out);

/* EN: Validation errors before publication; no script is called.
 * RU: Ошибки проверки до публикации; скрипт не вызывается. */
enum GradientProblem
{
    GradientValid,              /* EN: Accepted. / RU: Допущен. */
    GradientInvalidKind,        /* EN: Unknown geometry. / RU: Неизвестный тип. */
    GradientInvalidSpread,      /* EN: Unknown spread. / RU: Неизвестный spread. */
    GradientInvalidInterpolation, /* EN: Unknown color policy. / RU: Неизвестный режим цвета. */
    GradientWrongMatrix,        /* EN: Matrix type mismatch. / RU: Неверный тип Matrix. */
    GradientInvalidMatrix,      /* EN: Noninvertible or out of bounds. / RU: Необратима или вне границ. */
    GradientInvalidStop,        /* EN: Invalid ratio or alpha. / RU: Неверная позиция или alpha. */
    GradientUnorderedStop       /* EN: Descending ratio. / RU: Убывающая позиция. */
};


/* EN: Decode the typed selectors and copy matrix coefficients into style.
 * Context owns the Matrix; no callbacks or allocations are made. The caller
 * publishes style only after GradientValid and after all stops are checked.
 * RU: Декодировать типизированные параметры и скопировать матрицу в style.
 * Matrix принадлежит context; без вызовов и выделений. Публикация только
 * после GradientValid и проверки всех точек. */
GradientProblem configure_graphics_gradient(FVM_Context *context, const FVM_Value &type,
    const FVM_Value &matrix, const FVM_Value &spread, const FVM_Value &interpolation,
    FVM_ClipGradient &style);


/* EN: Pack numeric AS3 color, alpha and ratio. previous is null for the
 * first stop, otherwise the immediately preceding copied stop. The caller
 * supplies a uint32-converted color. On failure out is unchanged.
 * RU: Упаковать числовые цвет AS3, alpha и ratio. previous — null для первой
 * точки, иначе предыдущая скопированная точка. color приведён к uint32.
 * При ошибке out не изменяется. */
GradientProblem pack_graphics_gradient_stop(unsigned long color, double alpha, double ratio,
    const FVM_GradientStop *previous, FVM_GradientStop &out);
}
#endif
