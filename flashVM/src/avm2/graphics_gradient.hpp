/* Copyright (c) 2026 bhgv
 * EN: Expose AS3 gradient selectors and validation to the Graphics binding.
 * RU: Предоставлять параметры и проверку градиентов AS3 для Graphics.
 */
#ifndef FVM_AVM2_GRAPHICS_GRADIENT_HPP
#define FVM_AVM2_GRAPHICS_GRADIENT_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Recognize the three gradient option classes.
 * RU: Распознать три класса параметров градиента. */
bool gradient_option_class(GlobalNative id);


/* EN: Return the exact AS3 string from an option class and counted key.
 * RU: Вернуть строку AS3 для данного класса и ключа. */
FVM_Result read_gradient_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out);
}
#endif
