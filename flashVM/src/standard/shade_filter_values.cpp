/* Copyright (c) 2026 bhgv
 * EN: Translate copied ActionScript parameters and colors into the common SWF filter model.
 * RU: Преобразование параметров и цветов ActionScript в общую модель фильтров SWF.
 */
#include "shade_filter.hpp"
#include "base_state.hpp"
#include "movieclip_storage.hpp"
#include "flashvm/property.h"
#include "flashvm/standard.h"
#include <cmath>
#include <cstring>

namespace
{
using namespace fvm_movieclip_storage;

const char *const class_names[] = { /* Filter names in SWF type order, with gaps for other native types. */
    "DropShadowFilter", 0, "GlowFilter", "BevelFilter", "GradientGlowFilter", 0, 0, "GradientBevelFilter"};
const char kind_key[] = "$shadeFilterKind";           /* Native filter identity on classes and instances. */
const char composite_key[] = "$shadeComposite";        /* Authored composition for effects without hideObject. */
const double radians_per_degree = 0.017453292519943295; /* Conversion between AVM1 degrees and SWF radians. */
const double rgb_modulus = 16777216.0;                  /* RGB properties use the low 24 bits. */
const double max_strength = 255.0;                     /* Supported shade amplitude. */
const double max_distance = 32767.0;                   /* SWF signed Fixed16 displacement bound. */
const double max_passes = 31.0;                        /* Maximum authored shading pass count. */


/* EN: Identify a shade kind that needs gradient stops. / RU: Определить тип с градиентной палитрой. */
bool gradient(unsigned int kind)
{
    return kind == FVM_FILTER_GRADIENT_GLOW || kind == FVM_FILTER_GRADIENT_BEVEL;
}


/* [GC:] EN: Coerce the borrowed value and bound it to a finite renderer option.
 * RU: Преобразовать заимствованное значение в ограниченный конечный параметр. */
FVM_Result numeric(FVM_Context *context, const FVM_Value &value, double low, double high, double &out)
{
    FVM_Result result = fvm_value_to_number(context, &value, &out);
    if (result == FVM_OK)
    {
        out = out != out ? 0 : out < low ? low : out > high ? high : out;
    }
    return result;
}


/* [GC:] EN: Read a filter option without traversing user-modified prototypes during painting.
 * RU: Прочитать свойство фильтра без обхода пользовательского прототипа при отрисовке. */
FVM_Value own_option(FVM_Object *filter, const char *name)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    field(filter, name, value);
    return value;
}


/* [GC:] EN: Read a single public number option into out.
 * RU: Прочитать один числовой параметр фильтра в out. */
FVM_Result option(FVM_Context *context, FVM_Object *filter, const char *name, double low, double high, double &out)
{
    return numeric(context, own_option(filter, name), low, high, out);
}


/* [GC:] EN: Read Boolean filter flags through the public object binding.
 * RU: Прочитать логическое свойство через открытое имя объекта. */
FVM_Result flag(FVM_Context *context, FVM_Object *filter, const char *name, bool &out)
{
    const FVM_Value input = own_option(filter, name);
    FVM_Value value;
    const FVM_Result result = fvm_exec_to_boolean(context, &input, &value);
    if (result == FVM_OK)
    {
        out = value.boolean != 0;
    }
    return result;
}


/* EN: Map a bounded RGB number and opacity fraction to renderer channels.
 * RU: Преобразовать ограниченное RGB и долю непрозрачности в каналы рендера. */
FVM_RasterColor rgba(double rgb, double alpha)
{
    rgb = std::fmod(rgb, rgb_modulus);
    if (rgb < 0)
    {
        rgb += rgb_modulus;
    }
    const unsigned long bits = (unsigned long)rgb;
    FVM_RasterColor result = {(unsigned char)(bits >> 16), (unsigned char)(bits >> 8), (unsigned char)bits,
        (unsigned char)(alpha * 255.0 + 0.5)};
    return result;
}


/* EN: Pack copied sRGB channels as an ActionScript RGB number.
 * RU: Упаковать каналы sRGB в число RGB ActionScript. */
double packed(const FVM_RasterColor &color)
{
    return (double)(((unsigned long)color.r << 16) | ((unsigned long)color.g << 8) | color.b);
}


/* [GC:] EN: Read the public RGB and alpha properties of one constant color.
 * RU: Прочитать открытые RGB и alpha одного постоянного цвета. */
FVM_Result color(FVM_Context *context, FVM_Object *filter, const char *rgb_name, const char *alpha_name,
    FVM_RasterColor &out)
{
    double rgb = 0, alpha = 0;
    FVM_Result result = option(context, filter, rgb_name, -rgb_modulus, rgb_modulus, rgb);
    if (result == FVM_OK)
    {
        result = option(context, filter, alpha_name, 0, 1, alpha);
    }
    if (result == FVM_OK)
    {
        out = rgba(rgb, alpha);
    }
    return result;
}


/* [GC:] EN: Copy parallel gradient array slots into independent bounded stops.
 * RU: Скопировать параллельные списки градиента в ограниченный набор точек. */
FVM_Result read_ramp(FVM_Context *context, FVM_Object *filter, fvm_detail::vector<FVM_FilterStop> &stops)
{
    const char *const keys[] = {"colors", "alphas", "ratios"};
    FVM_Object *arrays[3] = {0, 0, 0};
    unsigned long count = FVM_FILTER_GRADIENT_STOPS;
    for (unsigned int i = 0; i < 3; ++i)
    {
        const FVM_Value array = own_option(filter, keys[i]);
        if (array.type != FVM_VALUE_OBJECT || !array.object || array.object->resource_kind != FVM_RESOURCE_ARRAY)
        {
            return FVM_OK;
        }
        arrays[i] = array.object;
        const FVM_Value &length = array.object->resource_result;
        if (length.type == FVM_VALUE_NUMBER && length.number >= 0 && length.number < count)
        {
            count = (unsigned long)length.number;
        }
    }
    for (unsigned long slot = 0; slot < count; ++slot)
    {
        const double lower[] = {-rgb_modulus, 0, 0};
        const double upper[] = {rgb_modulus, 1, 255};
        double values[3];
        for (unsigned int channel = 0; channel < 3; ++channel)
        {
            const Slots::const_iterator value = arrays[channel]->indexed.find(slot);
            FVM_Value input;
            fvm_value_undefined(&input);
            if (value != arrays[channel]->indexed.end())
            {
                input = value->second;
            }
            const FVM_Result result = numeric(context, input, lower[channel], upper[channel], values[channel]);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const FVM_FilterStop stop = {(unsigned int)values[2], rgba(values[0], values[1])};
        stops.push_back(stop);
    }
    return FVM_OK;
}


/* [GC:] EN: Build the three independent AVM1 arrays of gradient stops.
 * RU: Создать три отдельных массива AVM1 для точек градиента. */
FVM_Result write_ramp(FVM_Context *context, FVM_Object *filter, const fvm_detail::vector<FVM_FilterStop> &stops)
{
    const char *const keys[] = {"colors", "alphas", "ratios"};
    for (unsigned int i = 0; i < 3; ++i)
    {
        FVM_Object *array = 0;
        FVM_Result result = fvm_array_create_like(context, 0, (unsigned long)stops.size(), &array, true);
        for (unsigned long j = 0; result == FVM_OK && j < stops.size(); ++j)
        {
            const FVM_FilterStop &stop = stops[j];
            const double values[] = {packed(stop.color), stop.color.a / 255.0, (double)stop.ratio};
            result = fvm_array_store_own(context, array, j, number(values[i]));
        }
        if (result != FVM_OK)
        {
            return result;
        }
        filter->properties[keys[i]] = object(array);
    }
    return FVM_OK;
}


/* [GC:] EN: Decode the common geometric options and compositing controls.
 * RU: Прочитать общие параметры геометрии и композиции эффекта. */
FVM_Result read_geometry(FVM_Context *context, FVM_Object *filter, FVM_DisplayFilter &out)
{
    const char *const keys[] = {"blurX", "blurY", "strength", "distance", "angle", "quality"};
    const double lower[] = {0, 0, 0, -max_distance, -360, 0};
    const double upper[] = {FVM_FILTER_MAX_BLUR, FVM_FILTER_MAX_BLUR, max_strength, max_distance, 360, max_passes};
    double angle = 0, passes = 0;
    double *const destination[] = {&out.blur_x, &out.blur_y, &out.strength, &out.distance, &angle, &passes};
    FVM_Result result = FVM_OK;
    for (unsigned int i = 0; result == FVM_OK && i < sizeof(keys) / sizeof(keys[0]); ++i)
    {
        result = option(context, filter, keys[i], lower[i], upper[i], *destination[i]);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    out.passes = (unsigned int)passes;
    out.angle = angle * radians_per_degree;
    result = flag(context, filter, "knockout", out.knockout);
    if (result != FVM_OK)
    {
        return result;
    }
    if (out.kind == FVM_FILTER_GLOW || out.kind == FVM_FILTER_SHADOW)
    {
        bool hide = false;
        result = flag(context, filter, "inner", out.inner);
        if (result == FVM_OK && out.kind == FVM_FILTER_SHADOW)
        {
            result = flag(context, filter, "hideObject", hide);
            out.composite = !hide;
        }
        return result;
    }
    const FVM_Value type = own_option(filter, "type");
    if (type.type == FVM_VALUE_STRING)
    {
        const size_t size = fvm_string_size(type);
        out.inner = size == 5 && !std::memcmp(type.string, "inner", 5);
        out.on_top = size == 4 && !std::memcmp(type.string, "full", 4);
    }
    return result;
}


/* [GC:] EN: Store copied Boolean or RGB options on an unpublished filter.
 * RU: Записать скопированный логический параметр или цвет в новый фильтр. */
void write_flags(FVM_Object *filter, const FVM_DisplayFilter &value)
{
    FVM_Value flag_value;
    fvm_value_boolean(&flag_value, value.knockout);
    filter->properties["knockout"] = flag_value;
    if (value.kind == FVM_FILTER_SHADOW || value.kind == FVM_FILTER_GLOW)
    {
        fvm_value_boolean(&flag_value, value.inner);
        filter->properties["inner"] = flag_value;
        filter->properties["color"] = number(packed(value.colors[0]));
        filter->properties["alpha"] = number(value.colors[0].a / 255.0);
    }
    if (value.kind == FVM_FILTER_SHADOW)
    {
        fvm_value_boolean(&flag_value, !value.composite);
        filter->properties["hideObject"] = flag_value;
    }
    if (value.kind == FVM_FILTER_BEVEL)
    {
        filter->properties["shadowColor"] = number(packed(value.colors[0]));
        filter->properties["shadowAlpha"] = number(value.colors[0].a / 255.0);
        filter->properties["highlightColor"] = number(packed(value.colors[1]));
        filter->properties["highlightAlpha"] = number(value.colors[1].a / 255.0);
    }
}
}


/* EN/RU: See shade_filter.hpp. / См. shade_filter.hpp. */
const char *fvm_shade_filter_name(unsigned int kind)
{
    return kind < sizeof(class_names) / sizeof(class_names[0]) ? class_names[kind] : 0;
}


/* EN/RU: See shade_filter.hpp. / См. shade_filter.hpp. */
int fvm_shade_filter_kind(FVM_Object *filter)
{
    unsigned long kind = 0;
    if (!filter || !filter->prototype || integer_field(filter, kind_key, FVM_FILTER_GRADIENT_BEVEL, kind) != FVM_OK ||
        !fvm_shade_filter_name(static_cast<unsigned int>(kind)))
    {
        return -1;
    }
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &methods = filter->prototype->methods;
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator clone = methods.find("clone");
    return clone != methods.end() && fvm_shade_filter_callback_id(clone->second.callback) ? static_cast<int>(kind) : -1;
}


/* [GC:] EN/RU: See shade_filter.hpp. / См. shade_filter.hpp. */
FVM_Result fvm_shade_filter_read(FVM_Context *context, FVM_Object *filter, FVM_DisplayFilter &out, bool &known)
{
    unsigned long kind = 0;
    known = filter && filter->owner == context &&
        integer_field(filter, kind_key, FVM_FILTER_GRADIENT_BEVEL, kind) == FVM_OK &&
        fvm_shade_filter_name((unsigned int)kind);
    if (!known)
    {
        return FVM_OK;
    }
    out.kind = (unsigned int)kind;
    const FVM_Value composite = own_option(filter, composite_key);
    out.composite = composite.type != FVM_VALUE_BOOLEAN || composite.boolean != 0;
    FVM_Result result = read_geometry(context, filter, out);
    if (result != FVM_OK)
    {
        return result;
    }
    if (gradient(out.kind))
    {
        return read_ramp(context, filter, out.stops);
    }
    if (out.kind == FVM_FILTER_BEVEL)
    {
        result = color(context, filter, "shadowColor", "shadowAlpha", out.colors[0]);
        return result == FVM_OK ? color(context, filter, "highlightColor", "highlightAlpha", out.colors[1]) : result;
    }
    return color(context, filter, "color", "alpha", out.colors[0]);
}


/* [GC:] EN/RU: See shade_filter.hpp. / См. shade_filter.hpp. */
FVM_Result fvm_shade_filter_create(FVM_Context *context, FVM_Object *klass, const FVM_DisplayFilter &values,
    FVM_Object **out)
{
    FVM_Object *prototype = 0, *filter = 0;
    FVM_Result result = private_object(klass, "prototype", prototype);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &filter);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    filter->prototype = prototype;
    filter->properties[kind_key] = number(values.kind);
    filter->attributes[kind_key] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    FVM_Value composite;
    fvm_value_boolean(&composite, values.composite);
    filter->properties[composite_key] = composite;
    filter->attributes[composite_key] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    filter->properties["blurX"] = number(values.blur_x);
    filter->properties["blurY"] = number(values.blur_y);
    filter->properties["quality"] = number(values.passes);
    filter->properties["strength"] = number(values.strength);
    if (values.kind != FVM_FILTER_GLOW)
    {
        filter->properties["distance"] = number(values.distance);
        filter->properties["angle"] = number(values.angle / radians_per_degree);
    }
    write_flags(filter, values);
    if (values.kind != FVM_FILTER_SHADOW && values.kind != FVM_FILTER_GLOW)
    {
        const char *type = values.inner ? "inner" : values.on_top ? "full" : "outer";
        FVM_Value text;
        result = fvm_value_string(&text, type);
        if (result == FVM_OK)
        {
            /* The three static strings remain valid through object and context lifetime. */
            filter->properties["type"] = text;
        }
    }
    if (result == FVM_OK && gradient(values.kind))
    {
        result = write_ramp(context, filter, values.stops);
    }
    if (result == FVM_OK)
    {
        *out = filter;
    }
    return result;
}
