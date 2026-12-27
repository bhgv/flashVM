/* Copyright (c) 2026 bhgv
 * EN: Copy SWF8 filter arrays between script and retained scene state.
 * RU: Копирование массивов фильтров SWF8 между скриптом и состоянием сцены.
 */
#include "clip_filters.hpp"
#include "clip_filter_state.hpp"
#include "clip_shader_state.hpp"
#include "../avm2/shader_filter_layer.hpp"
#include "blur.hpp"
#include "convolution.hpp"
#include "displacement_filter.hpp"
#include "shade_filter.hpp"
#include "base_state.hpp"
#include "movieclip_storage.hpp"
#include "text_edit.hpp"
#include "../swf/display_filters.hpp"
#include "../swf/retained_bytes.hpp"
#include "flashvm/property.h"
#include "../core/native_call_guard.hpp"
#include <cstring>

namespace
{
using namespace fvm_movieclip_storage;

const char filters_key[] = "swf_filters";     /* Shared state key for PlaceObject3 and script assignment. */
const char cache_key[] = "swf_cache";         /* Explicit authored or script cache preference. */
const unsigned int version_flags = 0x1000U; /* The display property first appears in SWF8. */
const unsigned long get_id = 4992U;          /* Stable graph callback for copying the filter array out. */
const unsigned long put_id = 4993U;          /* Stable graph callback for assigning a filter array. */
const unsigned long get_cache_id = 5060U;    /* Stable graph callback for the effective cache preference. */
const unsigned long put_cache_id = 5061U;    /* Stable graph callback for the explicit cache preference. */


/* [GC:] EN: Resolve an attached TextField's display wrapper, or use its standalone state.
 * RU: Найти обёртку прикреплённого TextField или использовать его собственное состояние. */
FVM_Result effect_state(FVM_Object *self, FVM_Object *&data)
{
    if (self && self->resource_kind == FVM_RESOURCE_TEXT_FIELD)
    {
        FVM_Object *wrapper = 0;
        if (private_object(self, "_text_owner", wrapper) == FVM_OK && fvm_movieclip_text_field(wrapper) == self)
        {
            return state(wrapper, data);
        }
        data = self;
        return FVM_OK;
    }
    return state(self, data);
}


/* [GC:] EN: Read a supported native filter as a detached renderer model.
 * RU: Прочитать нативный фильтр как независимые параметры рендера. */
FVM_Result read_filter(FVM_Context *context, FVM_Object *filter, FVM_DisplayFilter &out, FVM_Object *&map, bool &known)
{
    double values[FVM_FILTER_MATRIX_VALUES];
    known = true;
    map = 0;
    const FVM_Result shader = fvm_avm2::read_shader_layer(context, filter, out);
    if (shader != FVM_NOT_FOUND)
    {
        return shader;
    }
    if (fvm_displacement_read(context, filter, out.displacement, map))
    {
        out.kind = FVM_FILTER_DISPLACEMENT;
        return FVM_OK;
    }
    if (fvm_blur_values(context, filter, values))
    {
        out.kind = FVM_FILTER_BLUR;
        out.blur_x = values[0];
        out.blur_y = values[1];
        out.passes = (unsigned int)values[2];
        return FVM_OK;
    }
    if (fvm_filter_matrix(context, filter, values))
    {
        out.kind = FVM_FILTER_COLOR_MATRIX;
        out.matrix.assign(values, values + FVM_FILTER_MATRIX_VALUES);
        return FVM_OK;
    }
    FVM_Convolution kernel;
    if (fvm_convolution_values(context, filter, kernel))
    {
        out.kind = FVM_FILTER_CONVOLUTION;
        out.columns = (unsigned int)kernel.parameters[FVM_CONVOLUTION_X];
        out.rows = (unsigned int)kernel.parameters[FVM_CONVOLUTION_Y];
        out.divisor = kernel.parameters[FVM_CONVOLUTION_DIVISOR];
        out.bias = kernel.parameters[FVM_CONVOLUTION_BIAS];
        out.clamp = kernel.parameters[FVM_CONVOLUTION_CLAMP] != 0;
        out.preserve_alpha = kernel.parameters[FVM_CONVOLUTION_PRESERVE] != 0;
        const unsigned long rgb = (unsigned long)kernel.parameters[FVM_CONVOLUTION_COLOR];
        out.colors[0].r = (unsigned char)(rgb >> 16);
        out.colors[0].g = (unsigned char)(rgb >> 8);
        out.colors[0].b = (unsigned char)rgb;
        out.colors[0].a = (unsigned char)(kernel.parameters[FVM_CONVOLUTION_ALPHA] * 255.0 + 0.5);
        for (size_t i = 0; i < (size_t)out.columns * out.rows; ++i)
        {
            out.matrix.push_back(i < kernel.length ? kernel.matrix[i] : 0);
        }
        return FVM_OK;
    }
    return fvm_shade_filter_read(context, filter, out, known);
}


/* [GC:] EN: Build a fresh numeric matrix array from copied filter coefficients.
 * RU: Создать числовой массив из скопированных коэффициентов фильтра. */
FVM_Result matrix_array(FVM_Context *context, const fvm_detail::vector<double> &values, FVM_Value &out)
{
    FVM_Object *array = 0;
    FVM_Result result = fvm_array_create_like(context, 0, (unsigned long)values.size(), &array, true);
    for (unsigned long i = 0; result == FVM_OK && i < values.size(); ++i)
    {
        result = fvm_array_store_own(context, array, i, number(values[i]));
    }
    if (result == FVM_OK)
    {
        out = object(array);
    }
    return result;
}


/* [GC:] EN: Make an independent typed AVM1 copy from a renderer model.
 * RU: Создать независимый типизированный объект AVM1 из параметров рендера. */
FVM_Result make_filter(FVM_Context *context, FVM_Object *factory, const FVM_DisplayFilter &spec,
    FVM_Object *map, FVM_Object **out)
{
    FVM_Object *klass = 0;
    if (spec.kind == FVM_FILTER_SHADER)
    {
        return fvm_avm2::make_shader_layer(context, spec, out);
    }
    if (spec.kind == FVM_FILTER_DISPLACEMENT)
    {
        const FVM_Result result = private_object(factory, "DisplacementMapFilter", klass);
        return result == FVM_OK ? fvm_displacement_create(context, klass, spec.displacement, map, out) : result;
    }
    const char *shade = fvm_shade_filter_name(spec.kind);
    if (shade)
    {
        const FVM_Result result = private_object(factory, shade, klass);
        return result == FVM_OK ? fvm_shade_filter_create(context, klass, spec, out) : result;
    }
    const char *name = spec.kind == FVM_FILTER_BLUR ? "BlurFilter" :
        spec.kind == FVM_FILTER_COLOR_MATRIX ? "ColorMatrixFilter" : "ConvolutionFilter";
    FVM_Result result = private_object(factory, name, klass);
    if (result != FVM_OK)
    {
        return result;
    }
    if (spec.kind == FVM_FILTER_BLUR)
    {
        const FVM_Value args[] = {number(spec.blur_x), number(spec.blur_y), number(spec.passes)};
        return fvm_function_construct(context, klass, 3, args, out);
    }
    FVM_Value matrix;
    result = matrix_array(context, spec.matrix, matrix);
    if (result != FVM_OK)
    {
        return result;
    }
    if (spec.kind == FVM_FILTER_COLOR_MATRIX)
    {
        return fvm_function_construct(context, klass, 1, &matrix, out);
    }
    const FVM_RasterColor &color = spec.colors[0];
    const unsigned long rgb = ((unsigned long)color.r << 16) | ((unsigned long)color.g << 8) | color.b;
    FVM_Value args[] = {number(spec.columns), number(spec.rows), matrix, number(spec.divisor),
        number(spec.bias), number(0), number(0), number((double)rgb), number(color.a / 255.0)};
    fvm_value_boolean(&args[5], spec.preserve_alpha);
    fvm_value_boolean(&args[6], spec.clamp);
    return fvm_function_construct(context, klass, sizeof(args) / sizeof(args[0]), args, out);
}


/* [GC:] EN: Build an Array with detached filter objects, preserving the renderer order.
 * RU: Создать массив независимых фильтров, сохраняя порядок рендера. */
FVM_Result make_array(FVM_Context *context, FVM_Object *factory, const fvm_detail::vector<FVM_DisplayFilter> &values,
    FVM_Object *const *maps, FVM_Value &out)
{
    FVM_Object *array = 0;
    const unsigned long count = (unsigned long)values.size();
    FVM_Result result = fvm_array_create_like(context, 0, count, &array, true);
    for (unsigned long i = 0; result == FVM_OK && i < count; ++i)
    {
        FVM_Object *filter = 0;
        result = make_filter(context, factory, values[i], maps[i], &filter);
        if (result == FVM_OK)
        {
            result = fvm_array_store_own(context, array, i, object(filter));
        }
    }
    if (result == FVM_OK)
    {
        out = object(array);
    }
    return result;
}


/* [GC:] EN: Collect the first supported filters in the input Array under the scene bound.
 * RU: Прочитать поддерживаемые фильтры из массива в пределах лимита сцены. */
FVM_Result read_array(FVM_Context *context, FVM_Object *array, fvm_detail::vector<FVM_DisplayFilter> &out, FVM_Object **maps)
{
    FVM_Value entries[FVM_FILTER_MAX_COUNT];
    unsigned int count = 0;
    for (unsigned long i = 0; i < FVM_FILTER_MAX_COUNT; ++i)
    {
        const Slots::const_iterator slot = array->indexed.find(i);
        if (slot != array->indexed.end() && slot->second.type == FVM_VALUE_OBJECT && slot->second.object)
        {
            entries[count++] = slot->second;
        }
    }
    size_t shader_bytes = 0;
    for (unsigned int i = 0; i < count; ++i)
    {
        FVM_DisplayFilter spec;
        bool known = false;
        const FVM_Result result = read_filter(context, entries[i].object, spec, maps[out.size()], known);
        if (result != FVM_OK)
        {
            return result;
        }
        if (known)
        {
            if (!fvm_clip_shader_admit(spec, shader_bytes))
            {
                return FVM_OUT_OF_MEMORY;
            }
            out.push_back(spec);
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Return a detached Array based on the object's current authored or script filters.
 * RU: Вернуть отдельный массив текущих авторских или присвоенных фильтров объекта. */
FVM_Result get(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *userdata)
{
    FVM_Object *data = 0;
    if (effect_state(self, data) != FVM_OK)
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_DisplayFilter> values;
    FVM_Object *maps[FVM_FILTER_MAX_COUNT] = {0};
    const Properties::const_iterator existing = data->properties.find(filters_key);
    const FVM_Result result = existing == data->properties.end() ? FVM_OK :
        fvm_clip_filter_values(data, existing->second, values, maps);
    return result == FVM_OK ? make_array(context, static_cast<FVM_Object *>(userdata), values, maps, *out) : result;
}


/* [GC:] EN: Convert and copy a replacement filter list before publishing any scene changes.
 * RU: Преобразовать и скопировать список фильтров до публикации изменений сцены. */
FVM_Result put(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *)
{
    FVM_Object *data = 0;
    if (!argc || effect_state(self, data) != FVM_OK)
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_DisplayFilter> values;
    FVM_Object *maps[FVM_FILTER_MAX_COUNT] = {0};
    FVM_Result result = FVM_OK;
    if (argv->type == FVM_VALUE_OBJECT && argv->object && argv->object->resource_kind == FVM_RESOURCE_ARRAY)
    {
        result = read_array(context, argv->object, values, maps);
    }
    FVM_Value snapshot;
    if (result == FVM_OK && !values.empty())
    {
        result = fvm_clip_filter_store(context, values, maps, snapshot);
    }
    if (result != FVM_OK || effect_state(self, data) != FVM_OK)
    {
        return result;
    }
    if (values.empty())
    {
        data->properties.erase(filters_key);
    }
    else
    {
        data->properties[filters_key] = snapshot;
    }
    return fvm_stage_request_update(context);
}


/* [GC:] EN: Expose the explicit cache request and the isolation required by active filters.
 * RU: Вернуть явное предпочтение кэша с учётом обязательного слоя активных фильтров. */
FVM_Result cache_get(FVM_Context *, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = 0;
    if (effect_state(self, data) == FVM_OK)
    {
        fvm_value_boolean(out, fvm_clip_uses_bitmap_cache(data));
    }
    return FVM_OK;
}


/* [GC:] EN: Retain the requested value even when an active filter forces an isolated layer.
 * RU: Сохранить запрошенное значение, даже когда активный фильтр требует отдельного слоя. */
FVM_Result cache_put(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *)
{
    FVM_Object *data = 0;
    if (!argc || effect_state(self, data) != FVM_OK)
    {
        return FVM_OK;
    }
    FVM_Value enabled;
    const FVM_Result result = fvm_exec_to_boolean(context, argv, &enabled);
    if (result != FVM_OK)
    {
        return result;
    }
    if (enabled.boolean)
    {
        data->properties[cache_key] = number(1);
    }
    else
    {
        data->properties.erase(cache_key);
    }
    return fvm_stage_request_update(context);
}
}


/* [GC:] EN: AVM2 replaces the native prototype on some display instances.
 * Read the same retained effect state and factory as the AVM1 accessor.
 * RU: AVM2 заменяет нативный прототип у некоторых объектов сцены.
 * Читать то же состояние эффектов и фабрику, что и accessor AVM1. */
FVM_Result fvm_clip_effect_read(FVM_Context *context, FVM_Object *clip, bool filters, FVM_Value &out)
{
    if (!context || !clip || clip->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    if (!filters)
    {
        return cache_get(context, clip, 0, 0, &out, 0);
    }
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator entry =
        context->constructors.find("flash.filters.ColorMatrixFilter");
    FVM_Object *factory = entry == context->constructors.end() ? 0 : entry->second.root;
    if (!factory || factory->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return get(context, clip, 0, 0, &out, factory);
}


/* [GC:] EN: Publish a copied effect snapshot through the existing renderer
 * state change and update request, independent of interpreter/JIT.
 * RU: Опубликовать копию эффектов через существующую смену состояния
 * рендера и запрос обновления, независимо от интерпретатора/JIT. */
FVM_Result fvm_clip_effect_write(FVM_Context *context, FVM_Object *clip, bool filters, const FVM_Value &value)
{
    if (!context || !clip || clip->owner != context || fvm_validate_value(context, &value) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    FVM_Value ignored;
    fvm_value_undefined(&ignored);
    return filters ? put(context, clip, 1, &value, &ignored, 0) :
        cache_put(context, clip, 1, &value, &ignored, 0);
}


/* EN/RU: See clip_filters.hpp. / См. clip_filters.hpp. */
bool fvm_clip_cache_requested(const FVM_Object *state)
{
    for (Properties::const_iterator value = state->properties.begin(); value != state->properties.end(); ++value)
    {
        if (value->first.size() == sizeof(cache_key) - 1 &&
            std::memcmp(value->first.data(), cache_key, sizeof(cache_key) - 1) == 0)
        {
            return value->second.type == FVM_VALUE_NUMBER && value->second.number != 0;
        }
    }
    return false;
}


/* EN/RU: See clip_filters.hpp. / См. clip_filters.hpp. */
bool fvm_clip_uses_bitmap_cache(const FVM_Object *state)
{
    return fvm_clip_cache_requested(state) || state->properties.find(filters_key) != state->properties.end();
}


/* [GC:] EN/RU: See clip_filters.hpp. / См. clip_filters.hpp. */
void fvm_clip_filters_install(FVM_Object *prototype, FVM_Object *factory)
{
    FVM_AccessorEntry entry;
    entry.getter = get;
    entry.setter = put;
    entry.root = factory;
    entry.userdata = factory;
    prototype->accessors["filters"] = entry;
    prototype->attributes["filters"] = FVM_PROPERTY_BUILTIN_FLAGS | version_flags;
    FVM_AccessorEntry cache;
    cache.getter = cache_get;
    cache.setter = cache_put;
    prototype->accessors["cacheAsBitmap"] = cache;
    prototype->attributes["cacheAsBitmap"] = FVM_PROPERTY_BUILTIN_FLAGS | version_flags;
}


/* [GC:] EN/RU: See clip_filters.hpp. / См. clip_filters.hpp. */
bool fvm_clip_filters_install_textfield(FVM_Context *context, FVM_Object *field)
{
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator entry =
        context->constructors.find("flash.filters.ColorMatrixFilter");
    FVM_Object *factory = entry == context->constructors.end() ? 0 : entry->second.root;
    FVM_Object *klass = 0;
    if (!factory || factory->owner != context || private_object(factory, "ColorMatrixFilter", klass) != FVM_OK ||
        !klass || klass->resource_kind != FVM_RESOURCE_COLOR_MATRIX_FILTER_CLASS)
    {
        return false;
    }
    fvm_clip_filters_install(field, factory);
    return true;
}


/* [GC:] EN/RU: See clip_filters.hpp. / См. clip_filters.hpp. */
FVM_Result fvm_clip_filter_values(FVM_Object *state, const FVM_Value &value, fvm_detail::vector<FVM_DisplayFilter> &out,
    FVM_Object **maps)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != state->owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (value.object->resource_kind == FVM_RESOURCE_ARRAY)
    {
        return fvm_clip_filter_restore(value.object, out, maps);
    }
    const Slots::const_iterator code = value.object->indexed.find(0);
    if (code == value.object->indexed.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<unsigned char> bytes;
    FVM_Result result = fvm_swf::load_block(code->second, FVM_FILTER_MAX_LIST_BYTES, bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_SWFReader reader(bytes.begin(), bytes.size());
    result = fvm_swf_read_filters(reader, out);
    return result == FVM_OK && !reader.finished() ? FVM_INVALID_ARGUMENT : result;
}


/* EN/RU: See clip_filters.hpp. / См. clip_filters.hpp. */
unsigned long fvm_clip_filter_callback_id(FVM_NativeFunction callback)
{
    return callback == get ? get_id : callback == put ? put_id :
        callback == cache_get ? get_cache_id : callback == cache_put ? put_cache_id : 0;
}


/* EN/RU: See clip_filters.hpp. / См. clip_filters.hpp. */
FVM_NativeFunction fvm_clip_filter_callback_from_id(unsigned long id)
{
    return id == get_id ? get : id == put_id ? put : id == get_cache_id ? cache_get : id == put_cache_id ? cache_put : 0;
}
