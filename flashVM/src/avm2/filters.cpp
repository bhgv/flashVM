/* Copyright (c) 2026 bhgv
 * EN: Share filter constructors, copies and properties with the native renderer.
 * RU: Использовать общие конструкторы, копии и свойства фильтров нативного рендера.
 */
#include "filters.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../standard/blur.hpp"
#include "../standard/convolution.hpp"
#include "../standard/displacement_filter.hpp"
#include "../standard/shade_filter.hpp"
#include "../standard/filter_state.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: One public property and its declared AS3 type. Constructor fields are listed in argument order.
 * RU: Открытое свойство и его объявленный тип AS3. Поля конструктора заданы в порядке аргументов. */
struct Field
{
    const char *name; /* Exact case-sensitive property spelling. */
    Type type; /* Shared type used for constructor and setter coercions. */
};

const Field Blur[] = { /* BlurFilter constructor. */
    {"blurX", NumberType}, {"blurY", NumberType}, {"quality", IntType}};
const Field ColorMatrix[] = {{"matrix", ArrayType}}; /* ColorMatrixFilter constructor. */
const Field Shadow[] = { /* DropShadowFilter constructor. */
    {"distance", NumberType}, {"angle", NumberType}, {"color", UIntType}, {"alpha", NumberType},
    {"blurX", NumberType}, {"blurY", NumberType}, {"strength", NumberType}, {"quality", IntType},
    {"inner", BooleanType}, {"knockout", BooleanType}, {"hideObject", BooleanType}};
const Field Glow[] = { /* GlowFilter constructor. */
    {"color", UIntType}, {"alpha", NumberType}, {"blurX", NumberType}, {"blurY", NumberType},
    {"strength", NumberType}, {"quality", IntType}, {"inner", BooleanType}, {"knockout", BooleanType}};
const Field Bevel[] = { /* BevelFilter constructor. */
    {"distance", NumberType}, {"angle", NumberType}, {"highlightColor", UIntType}, {"highlightAlpha", NumberType},
    {"shadowColor", UIntType}, {"shadowAlpha", NumberType}, {"blurX", NumberType}, {"blurY", NumberType},
    {"strength", NumberType}, {"quality", IntType}, {"type", StringType}, {"knockout", BooleanType}};
const Field Gradient[] = { /* Both gradient filter constructors. */
    {"distance", NumberType}, {"angle", NumberType}, {"colors", ArrayType}, {"alphas", ArrayType},
    {"ratios", ArrayType}, {"blurX", NumberType}, {"blurY", NumberType}, {"strength", NumberType},
    {"quality", IntType}, {"type", StringType}, {"knockout", BooleanType}};
const Field Convolution[] = { /* ConvolutionFilter constructor. */
    {"matrixX", NumberType}, {"matrixY", NumberType}, {"matrix", ArrayType}, {"divisor", NumberType},
    {"bias", NumberType}, {"preserveAlpha", BooleanType}, {"clamp", BooleanType}, {"color", UIntType}, {"alpha", NumberType}};
const Field Displacement[] = { /* DisplacementMapFilter constructor. */
    {"mapBitmap", BitmapDataType}, {"mapPoint", PointType}, {"componentX", UIntType}, {"componentY", UIntType},
    {"scaleX", NumberType}, {"scaleY", NumberType}, {"mode", StringType}, {"color", UIntType}, {"alpha", NumberType}};


/* EN: Native factory and typed fields in the same order as the filter tokens.
 * RU: Нативный конструктор и типизированные поля в порядке маркеров фильтров. */
struct Filter
{
    const char *name; /* Qualified registry key. */
    const Field *fields; /* Borrowed static field table. */
    size_t count; /* Number of fields and maximum constructor arguments. */
};

const Filter Filters[] = { /* Indexed by the difference from NativeBitmapFilter. */
    {"flash.filters.BitmapFilter", 0, 0},
    {"flash.filters.BlurFilter", Blur, sizeof(Blur) / sizeof(*Blur)},
    {"flash.filters.ColorMatrixFilter", ColorMatrix, sizeof(ColorMatrix) / sizeof(*ColorMatrix)},
    {"flash.filters.DropShadowFilter", Shadow, sizeof(Shadow) / sizeof(*Shadow)},
    {"flash.filters.GlowFilter", Glow, sizeof(Glow) / sizeof(*Glow)},
    {"flash.filters.BevelFilter", Bevel, sizeof(Bevel) / sizeof(*Bevel)},
    {"flash.filters.GradientGlowFilter", Gradient, sizeof(Gradient) / sizeof(*Gradient)},
    {"flash.filters.GradientBevelFilter", Gradient, sizeof(Gradient) / sizeof(*Gradient)},
    {"flash.filters.ConvolutionFilter", Convolution, sizeof(Convolution) / sizeof(*Convolution)},
    {"flash.filters.DisplacementMapFilter", Displacement, sizeof(Displacement) / sizeof(*Displacement)}
};


/* EN: Identify shade filters backed by byte alpha in the renderer.
 * RU: Найти фильтры затенения с байтовой непрозрачностью в рендерере. */
bool shade(GlobalNative id)
{
    return id >= NativeDropShadowFilter && id <= NativeGradientBevelFilter;
}


/* EN: Identify a property whose AS3 alpha value is more precise than its raster representation.
 * RU: Найти свойство, у которого непрозрачность AS3 точнее растрового представления. */
bool opacity_field(const char *name)
{
    return !std::strcmp(name, "alpha") || !std::strcmp(name, "shadowAlpha") ||
        !std::strcmp(name, "highlightAlpha") || !std::strcmp(name, "alphas");
}


/* EN: Preserve a normalized numeric opacity. Leave already normalized nonnumeric inputs alone.
 * RU: Сохранить нормированную числовую непрозрачность. Остальные входы уже нормированы. */
void precise_opacity(const FVM_Value &source, FVM_Value &target)
{
    if (source.type == FVM_VALUE_NUMBER)
    {
        const double alpha = source.number;
        fvm_value_number(&target, alpha != alpha || alpha < 0 ? 0 : alpha > 1 ? 1 : alpha);
    }
}


/* [GC:] EN: Restore AS3 opacity on the fresh native filter. Reuse its detached,
 * bounded gradient array so the renderer's normalization and pointer ownership hold.
 * RU: Восстановить непрозрачность AS3 у нового фильтра. Использовать его
 * независимый ограниченный массив градиента с прежними правилами рендера и владения. */
void restore_opacity(FVM_Object &filter, const char *name, const FVM_Value &source)
{
    fvm_movieclip_storage::Properties::iterator member = filter.properties.find(name);
    if (member == filter.properties.end())
    {
        return;
    }
    FVM_Value &target = member->second;
    if (source.type == FVM_VALUE_OBJECT && source.object && source.object->resource_kind == FVM_RESOURCE_ARRAY &&
        target.type == FVM_VALUE_OBJECT && target.object && target.object->resource_kind == FVM_RESOURCE_ARRAY)
    {
        for (fvm_movieclip_storage::Slots::iterator item = target.object->indexed.begin();
             item != target.object->indexed.end(); ++item)
        {
            const fvm_movieclip_storage::Slots::const_iterator prior = source.object->indexed.find(item->first);
            if (prior != source.object->indexed.end())
            {
                precise_opacity(prior->second, item->second);
            }
        }
        return;
    }
    precise_opacity(source, target);
}


/* EN: Return the declared type of a writable property on the authenticated filter class.
 * RU: Вернуть объявленный тип доступного свойства распознанного класса фильтра. */
Type filter_property(GlobalNative id, const FVM_Value &key)
{
    const Filter &filter = Filters[id - NativeBitmapFilter];
    for (size_t i = 0; i < filter.count; ++i)
    {
        if (core_name(key, filter.fields[i].name))
        {
            return filter.fields[i].type;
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
    case FVM_CONVOLUTION_FILTER:
        return NativeConvolutionFilter;
    case FVM_RESOURCE_PLAIN_OBJECT:
        break;
    default:
        return NoNative;
    }
    switch (fvm_shade_filter_kind(value.object))
    {
    case FVM_FILTER_SHADOW:
        return NativeDropShadowFilter;
    case FVM_FILTER_GLOW:
        return NativeGlowFilter;
    case FVM_FILTER_BEVEL:
        return NativeBevelFilter;
    case FVM_FILTER_GRADIENT_GLOW:
        return NativeGradientGlowFilter;
    case FVM_FILTER_GRADIENT_BEVEL:
        return NativeGradientBevelFilter;
    default:
        return fvm_displacement_instance(context, value.object) ? NativeDisplacementMapFilter : NoNative;
    }
}


/* EN/RU: See filters.hpp. / См. filters.hpp. */
bool filter_option_class(GlobalNative id)
{
    return id >= NativeBitmapFilterQuality && id <= NativeDisplacementMapFilterMode;
}


/* EN/RU: See filters.hpp. / См. filters.hpp. */
FVM_Result read_filter_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeBitmapFilterQuality)
    {
        const char *const quality[] = {"LOW", "MEDIUM", "HIGH"};
        for (size_t i = 0; i < sizeof(quality) / sizeof(*quality); ++i)
        {
            if (core_name(name, quality[i]))
            {
                fvm_value_number(&out, i + 1);
                return FVM_OK;
            }
        }
        return FVM_NOT_FOUND;
    }
    const char *const positions[] = {"INNER", "OUTER", "FULL"};
    const char *const position_names[] = {"inner", "outer", "full"};
    const char *const modes[] = {"WRAP", "CLAMP", "IGNORE", "COLOR"};
    const char *const mode_names[] = {"wrap", "clamp", "ignore", "color"};
    const bool position = id == NativeBitmapFilterType;
    const char *const *labels = position ? positions : modes;
    const char *const *values = position ? position_names : mode_names;
    const size_t count = position ? sizeof(positions) / sizeof(*positions) : sizeof(modes) / sizeof(*modes);
    for (size_t i = 0; i < count; ++i)
    {
        if (core_name(name, labels[i]))
        {
            return fvm_value_string(&out, values[i]);
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::construct_filter(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    const Filter &factory = Filters[id - NativeBitmapFilter];
    if (count > factory.count)
    {
        return raise_error(script_.context, NativeArgumentError, "Wrong number of filter arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(script_.context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result status = coerce_operand(values[i], factory.fields[i].type, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Object *filter = 0;
    const FVM_Result status = fvm_construct(script_.context, factory.name,
        static_cast<unsigned int>(count), values.begin(), &filter);
    if (status == FVM_OK)
    {
        if (shade(id))
        {
            for (size_t i = 0; i < count; ++i)
            {
                const char *name = factory.fields[i].name;
                if (opacity_field(name))
                {
                    restore_opacity(*filter, name, values[i]);
                }
            }
        }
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
    if (count)
    {
        return raise_error(filter.owner, NativeArgumentError, "Filter clone takes no arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const FVM_Result status = fvm_object_call(filter.owner, &filter, "clone", 0, 0, &out);
    const GlobalNative id = filter_value_id(filter.owner, fvm_movieclip_storage::object(&filter));
    if (status == FVM_OK && shade(id) && out.type == FVM_VALUE_OBJECT && out.object)
    {
        const Filter &factory = Filters[id - NativeBitmapFilter];
        for (size_t i = 0; i < factory.count; ++i)
        {
            const char *name = factory.fields[i].name;
            FVM_Value value;
            if (opacity_field(name) && fvm_movieclip_storage::field(&filter, name, value) == FVM_OK)
            {
                restore_opacity(*out.object, name, value);
            }
        }
    }
    return status;
}
}
