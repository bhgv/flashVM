/* Copyright (c) 2026 bhgv
 * EN: Shared side-effect-free membership for FTE style and metric records.
 * RU: Общая проверка наличия полей стиля и метрик FTE без побочных эффектов.
 */
#ifndef FVM_AVM2_FTE_STYLE_MEMBERS_HPP
#define FVM_AVM2_FTE_STYLE_MEMBERS_HPP
#include "abc_ids.h"
#include "core_members.hpp"
#include "font_description.hpp"
#include "element_format.hpp"
#include "font_metrics_value.hpp"
#include "fte_config.hpp"

namespace fvm_avm2
{


/* EN: Identify one of the managed style or metric snapshot native IDs.
 * RU: Распознать нативный ID управляемого стиля или снимка метрик. */
inline bool fte_style_class(GlobalNative id)
{
    return id == NativeFontDescription || id == NativeElementFormat || id == NativeFontMetrics || fte_config_class(id);
}


/* EN: Check declared method arity without materializing a bound function.
 * RU: Проверить арность объявленного метода, не создавая связанную функцию. */
inline size_t fte_style_arity(GlobalNative id, const FVM_Value &name)
{
    if (fte_config_class(id))
    {
        return fte_config_arity(id, name);
    }
    return ((id == NativeFontDescription || id == NativeElementFormat) && core_name(name, "clone")) ||
        (id == NativeElementFormat && core_name(name, "getFontMetrics")) ? 0 : FVM_AVM2_NO_METHOD;
}


/* EN: Recognize fixed own properties and methods without reading their values.
 * RU: Распознать собственные фиксированные поля и методы без чтения значений. */
inline bool fte_style_member(GlobalNative id, const FVM_Value &name)
{
    return fte_config_property(id, name) || (id == NativeFontDescription && description_property(name)) ||
        (id == NativeElementFormat && element_format_property(name)) ||
        (id == NativeFontMetrics && font_metrics_property(name)) ||
        fte_style_arity(id, name) != FVM_AVM2_NO_METHOD;
}
}
#endif
