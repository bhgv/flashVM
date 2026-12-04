/* Copyright (c) 2026 bhgv
 * EN: Construct, clone and register the ActionScript shade filter classes.
 * RU: Создание, клонирование и регистрация классов теней и рельефа ActionScript.
 */
#include "shade_filter.hpp"
#include "movieclip_storage.hpp"
#include "flashvm/property.h"

namespace
{
using namespace fvm_movieclip_storage;

const char *const shadow_args[] = { /* DropShadowFilter signature order. */
    "distance", "angle", "color", "alpha", "blurX", "blurY", "strength", "quality", "inner", "knockout", "hideObject"};
const char *const glow_args[] = { /* GlowFilter signature order. */
    "color", "alpha", "blurX", "blurY", "strength", "quality", "inner", "knockout"};
const char *const bevel_args[] = { /* BevelFilter signature order. */
    "distance", "angle", "highlightColor", "highlightAlpha", "shadowColor", "shadowAlpha", "blurX", "blurY",
    "strength", "quality", "type", "knockout"};
const char *const gradient_args[] = { /* Shared gradient filter signature order. */
    "distance", "angle", "colors", "alphas", "ratios", "blurX", "blurY", "strength", "quality", "type", "knockout"};
const double default_angle = 0.7853981633974483; /* Default 45 degrees in SWF radians. */
const unsigned long construct_id = 4990U;      /* Portable shade filter constructor callback. */
const unsigned long clone_id = 4991U;          /* Portable shade filter clone callback. */
const char *const paths[] = {                   /* Native constructor registry names in wire-kind order. */
    "flash.filters.DropShadowFilter", 0, "flash.filters.GlowFilter", "flash.filters.BevelFilter",
    "flash.filters.GradientGlowFilter", 0, 0, "flash.filters.GradientBevelFilter"};


/* EN: Set the documented initial parameters for the selected shade.
 * RU: Установить начальные параметры выбранного фильтра. */
void initial(unsigned int kind, FVM_DisplayFilter &out)
{
    const FVM_RasterColor dark = {0, 0, 0, 255};
    const FVM_RasterColor light = {255, 255, 255, 255};
    const FVM_RasterColor red = {255, 0, 0, 255};
    const bool glow = kind == FVM_FILTER_GLOW;
    out.kind = kind;
    out.blur_x = out.blur_y = glow ? 6 : 4;
    out.strength = glow ? 2 : 1;
    out.passes = 1;
    out.angle = glow ? 0 : default_angle;
    out.distance = glow ? 0 : 4;
    out.colors[0] = glow ? red : dark;
    out.colors[1] = light;
    out.inner = kind != FVM_FILTER_GLOW && kind != FVM_FILTER_SHADOW;
}


/* EN: Map constructor arguments to the public field names of kind.
 * RU: Сопоставить аргументы конструктора открытым свойствам выбранного типа. */
const char *const *signature(unsigned int kind, size_t &count)
{
    if (kind == FVM_FILTER_SHADOW)
    {
        count = sizeof(shadow_args) / sizeof(shadow_args[0]);
        return shadow_args;
    }
    if (kind == FVM_FILTER_GLOW)
    {
        count = sizeof(glow_args) / sizeof(glow_args[0]);
        return glow_args;
    }
    if (kind == FVM_FILTER_BEVEL)
    {
        count = sizeof(bevel_args) / sizeof(bevel_args[0]);
        return bevel_args;
    }
    count = sizeof(gradient_args) / sizeof(gradient_args[0]);
    return gradient_args;
}


/* [GC:] EN: Normalize the counted inputs of the retained native class.
 * RU: Нормализовать аргументы сохранённого нативного класса. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *out,
    void *userdata)
{
    FVM_Object *klass = static_cast<FVM_Object *>(userdata), *staged = 0, *result_object = 0;
    unsigned long kind = 0;
    FVM_Result result = integer_field(klass, "$shadeFilterKind", FVM_FILTER_GRADIENT_BEVEL, kind);
    if (result != FVM_OK || !fvm_shade_filter_name((unsigned int)kind))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_DisplayFilter defaults;
    initial((unsigned int)kind, defaults);
    result = fvm_shade_filter_create(context, klass, defaults, &staged);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t count = 0;
    const char *const *keys = signature((unsigned int)kind, count);
    for (size_t i = 0; i < count && i < argc; ++i)
    {
        if (argv[i].type != FVM_VALUE_UNDEFINED)
        {
            staged->properties[keys[i]] = argv[i];
        }
    }
    FVM_DisplayFilter values;
    bool known = false;
    result = fvm_shade_filter_read(context, staged, values, known);
    if (result == FVM_OK && known)
    {
        result = fvm_shade_filter_create(context, klass, values, &result_object);
        if (result == FVM_OK)
        {
            *out = object(result_object);
        }
    }
    return result;
}


/* [GC:] EN: Copy the receiver's current parameters into an independent typed instance.
 * RU: Скопировать действующие параметры в отдельный экземпляр того же класса. */
FVM_Result clone(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out,
    void *userdata)
{
    FVM_DisplayFilter values;
    bool known = false;
    FVM_Object *copy = 0;
    FVM_Result result = fvm_shade_filter_read(context, self, values, known);
    if (result == FVM_OK && known)
    {
        result = fvm_shade_filter_create(context, static_cast<FVM_Object *>(userdata), values, &copy);
        if (result == FVM_OK)
        {
            *out = object(copy);
        }
    }
    return result;
}
}


/* [GC:] EN/RU: See shade_filter.hpp. / См. shade_filter.hpp. */
FVM_Result fvm_shade_filter_stage(FVM_Context *context, FVM_Object *space, FVM_Object *bindings, FVM_Object *base,
    FVM_Object *function, fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &constructors)
{
    for (unsigned int kind = 0; kind <= FVM_FILTER_GRADIENT_BEVEL; ++kind)
    {
        const char *name = fvm_shade_filter_name(kind);
        if (!name)
        {
            continue;
        }
        FVM_Object *klass = 0, *prototype = 0;
        FVM_Result result = fvm_object_create(context, &klass);
        if (result == FVM_OK)
        {
            result = fvm_object_create(context, &prototype);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        klass->prototype = function;
        prototype->prototype = base;
        klass->properties["prototype"] = object(prototype);
        klass->properties["$shadeFilterKind"] = number(kind);
        klass->attributes["prototype"] = FVM_PROPERTY_BUILTIN_FLAGS;
        klass->attributes["$shadeFilterKind"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        prototype->properties["constructor"] = object(klass);
        prototype->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
        FVM_NativeEntry callback;
        callback.callback = construct;
        callback.root = klass;
        callback.userdata = klass;
        klass->constructable = klass->invocable = callback;
        constructors[paths[kind]] = callback;
        callback.callback = clone;
        prototype->methods["clone"] = callback;
        prototype->attributes["clone"] = FVM_PROPERTY_BUILTIN_FLAGS;
        space->properties[name] = object(klass);
        bindings->properties[name] = object(klass);
    }
    return FVM_OK;
}


/* EN/RU: See shade_filter.hpp. / См. shade_filter.hpp. */
unsigned long fvm_shade_filter_callback_id(FVM_NativeFunction callback)
{
    return callback == construct ? construct_id : callback == clone ? clone_id : 0;
}


/* EN/RU: See shade_filter.hpp. / См. shade_filter.hpp. */
FVM_NativeFunction fvm_shade_filter_callback_from_id(unsigned long id)
{
    return id == construct_id ? construct : id == clone_id ? clone : 0;
}
