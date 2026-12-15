/* Copyright (c) 2026 bhgv
 * [GC:] EN: Validate values before publishing them in authored and captured slots.
 * RU: Проверять значения перед записью в авторские и захваченные слоты.
 */
#include "abc_ids.h"
#include "class_layout.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "script.hpp"

namespace fvm_avm2
{


/* EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result coerce_linked(const FVM_AVM2Movie &movie, FVM_Value &value, Type type, size_t klass)
{
    if (type != ClassInstanceType && type != ApplicationClassType)
    {
        return coerce(movie.owner, value, type);
    }
    if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        default_value(type, value);
        return FVM_OK;
    }
    return type == ClassInstanceType && matches_instance_type(movie, instance(movie, value).index, klass) ?
        FVM_OK : FVM_ERROR;
}


/* [GC:] EN/RU: See instance.hpp. / См. instance.hpp. */
FVM_Result coerce_slot(Script &script, const Slot &slot, FVM_Value &value)
{
    if (slot.type != ApplicationClassType || value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        return fvm_native_result(script.context, coerce_linked(script.movie, value, slot.type, slot.value_class), &value);
    }
    bool matched;
    const FVM_Result result = match_application_class(script, slot.value_class, value, matched);
    if (result == FVM_OK && !matched)
    {
        return raise_error(script.context, NativeTypeError, "Incompatible value for linked slot", FVM_AVM2_COERCION_ERROR);
    }
    return result;
}
}
