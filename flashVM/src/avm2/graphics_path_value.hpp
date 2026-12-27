/* Copyright (c) 2026 bhgv
 * EN: Live managed fields and members of the SWF 10 GraphicsPath class.
 * RU: Живые управляемые поля и методы класса GraphicsPath SWF 10.
 */
#ifndef FVM_AVM2_GRAPHICS_PATH_VALUE_HPP
#define FVM_AVM2_GRAPHICS_PATH_VALUE_HPP
#include "native_library.hpp"

namespace fvm_avm2
{
/* EN: Identify public fields and method arity. / RU: Определить открытые поля и арность. */
bool graphics_path_property(const FVM_Value &name);
size_t graphics_path_arity(const FVM_Value &name, FVM_Context *context);
FVM_Result read_graphics_path_field(FVM_Object &path, const FVM_Value &name, FVM_Value &out);

/* [GC:] EN: Coerce and publish one managed field, without copying a vector.
 * RU: Преобразовать и опубликовать одно управляемое поле без копирования вектора. */
FVM_Result write_graphics_path_field(FVM_Object &path, const FVM_Value &name, const FVM_Value &value);
}
#endif
