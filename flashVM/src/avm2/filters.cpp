/* Copyright (c) 2026 bhgv
 * EN: Share filter constructors, copies and properties with the native renderer.
 * RU: Использовать общие конструкторы, копии и свойства фильтров нативного рендера.
 */
#include "filters.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../standard/blur.hpp"
#include "../standard/filter_state.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Return the declared type of a supported writable filter property.
 * RU: Вернуть объявленный тип доступного для записи свойства фильтра. */
Type filter_property(GlobalNative id, const FVM_Value &key)
{
    if (id == NativeColorMatrixFilter && core_name(key, "matrix"))
    {
        return ArrayType;
    }
    if (id == NativeBlurFilter)
    {
        if (core_name(key, "blurX") || core_name(key, "blurY"))
        {
            return NumberType;
        }
        if (core_name(key, "quality"))
        {
            return IntType;
        }
    }
    return AnyType;
}
}


/* EN/RU: See filters.hpp. / См. filters.hpp. */
GlobalNative filter_value_id(FVM_Context *context, const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context)
    {
        return NoNative;
    }
    switch (value.object->resource_kind)
    {
    case FVM_BITMAP_FILTER:
        return NativeBitmapFilter;
    case FVM_BLUR_FILTER:
        return NativeBlurFilter;
    case FVM_COLOR_MATRIX_FILTER:
        return NativeColorMatrixFilter;
    default:
        return NoNative;
    }
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::construct_filter(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    const unsigned int maximum = id == NativeBlurFilter ? 3 : id == NativeColorMatrixFilter ? 1 : 0;
    if (count > maximum)
    {
        return raise_error(script_.context, NativeArgumentError, "Wrong number of filter arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(script_.context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const Type type = id == NativeColorMatrixFilter ? ArrayType : i == 2 ? IntType : NumberType;
        const FVM_Result status = coerce_operand(values[i], type, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    const char *const names[] = {"flash.filters.BitmapFilter", "flash.filters.BlurFilter", "flash.filters.ColorMatrixFilter"};
    FVM_Object *filter = 0;
    const FVM_Result status = fvm_construct(script_.context, names[id - NativeBitmapFilter],
        static_cast<unsigned int>(count), values.begin(), &filter);
    if (status == FVM_OK)
    {
        out = fvm_movieclip_storage::object(filter);
    }
    return status;
}


/* EN/RU: See filters.hpp. / См. filters.hpp. */
FVM_Result read_filter_property(FVM_Object &filter, GlobalNative id, const FVM_Value &key, FVM_Value &out)
{
    return filter_property(id, key) == AnyType ? FVM_NOT_FOUND :
        fvm_object_get_bytes(filter.owner, &filter, key.string, fvm_value_string_size(&key), &out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::write_filter(FVM_Object &filter, GlobalNative id, const FVM_Value &key, FVM_Value value)
{
    const Type type = filter_property(id, key);
    if (type == AnyType)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result status = coerce_operand(value, type, FVM_AVM2_NO_CLASS);
    return status == FVM_OK ? fvm_object_set_bytes(filter.owner, &filter, key.string, fvm_value_string_size(&key), &value) : status;
}


/* EN/RU: See filters.hpp. / См. filters.hpp. */
FVM_Result clone_filter(FVM_Object &filter, size_t count, FVM_Value &out)
{
    return count ? raise_error(filter.owner, NativeArgumentError, "Filter clone takes no arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR) :
        fvm_object_call(filter.owner, &filter, "clone", 0, 0, &out);
}
}
