/* Copyright (c) 2026 bhgv
 * EN: Retain authored effects on the timeline and copy them for raster playback.
 * RU: Хранение эффектов на шкале и их копирование для растрового вывода.
 */
#include "movieclip_effects.hpp"
#include "clip_filters.hpp"
#include "bitmap_state.hpp"
#include "../core/runtime.hpp"
#include "../core/pbj_work.hpp"
#include "../render/movie_raster_cache.hpp"
#include "movieclip_storage.hpp"
#include "flashvm/property.h"
#include <cmath>
#include <cstring>

namespace
{
using fvm_movieclip_storage::Properties;
using fvm_movieclip_storage::Slots;

#define FVM_BITMAP_CACHE_PREFLIGHT_RECORDS 128U /* Bound inspection before optional synchronous capture. */

const char *const blend_names[] = { /* Canonical ActionScript names in SWF selector order. */
    "normal", "layer", "multiply", "screen", "lighten", "darken", "difference", "add",
    "subtract", "invert", "alpha", "erase", "overlay", "hardlight"};
const char blend_key[] = "swf_blend";            /* Shared authored and script render state. */
const unsigned int blend_version = 0x1000U;     /* AVM1 property visibility starting in SWF8. */
const unsigned long get_blend_callback = 4971U; /* Stable native callback ID for graph encoding. */
const unsigned long set_blend_callback = 4972U; /* Stable native callback ID for graph encoding. */


/* EN: Charge bitmap fills before an optional capture copies their images.
 * RU: Учесть пиксели заливок до их копирования при необязательной записи. */
bool capture_bitmap_bytes(FVM_Object *part, size_t &available)
{
    const char *const fields[] = {"bitmap", "lineBitmap"};
    for (unsigned i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        FVM_Object *paint = 0, *image = 0;
        if (fvm_movieclip_storage::private_object(part, fields[i], paint) != FVM_OK)
        {
            continue;
        }
        if (!paint || fvm_movieclip_storage::private_object(paint, "source", image) != FVM_OK)
        {
            return false;
        }
        FVM_BitmapState *pixels = fvm_bitmap_paint_source(image);
        if (!pixels || pixels->deferred || pixels->pixels.size() > available)
        {
            return false;
        }
        available -= pixels->pixels.size();
    }
    return true;
}


/* EN: Admit ordinary synchronous cache captures without copying large or deferred textures.
 * RU: Допустить синхронную запись кэша без копирования больших или отложенных текстур. */
bool capture_fits(FVM_Object *data, size_t &available, unsigned &records)
{
    FVM_Object *paths = 0, *children = 0;
    if (!records || fvm_movieclip_storage::private_object(data, "paths", paths) != FVM_OK || !paths ||
        fvm_movieclip_storage::private_object(data, "children", children) != FVM_OK || !children)
    {
        return false;
    }
    --records;
    if (paths->indexed.size() > records)
    {
        return false;
    }
    records -= static_cast<unsigned>(paths->indexed.size());
    for (Slots::const_iterator i = paths->indexed.begin(); i != paths->indexed.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT || !i->second.object || !capture_bitmap_bytes(i->second.object, available))
        {
            return false;
        }
    }
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        FVM_Object *child = 0;
        if (i->second.type != FVM_VALUE_OBJECT || fvm_movieclip_storage::state(i->second.object, child) != FVM_OK ||
            !capture_fits(child, available, records))
        {
            return false;
        }
    }
    return true;
}


/* EN: Select a blend mode for a Number or String value, falling back to normal.
 * RU: Выбрать режим смешивания по числу или строке, иначе использовать normal. */
unsigned int blend_mode(const FVM_Value &value)
{
    if (value.type == FVM_VALUE_STRING)
    {
        const unsigned int mode = fvm_movieclip_blend_selector(value);
        return mode ? mode : static_cast<unsigned int>(FVM_BLEND_NORMAL);
    }
    if (value.type == FVM_VALUE_NUMBER && value.number >= FVM_BLEND_NORMAL && value.number <= FVM_BLEND_HARDLIGHT)
    {
        const unsigned int mode = (unsigned int)value.number;
        if (mode == value.number)
        {
            return mode;
        }
    }
    return FVM_BLEND_NORMAL;
}


/* [GC:] EN: Expose the effective blend mode as a canonical string.
 * RU: Вернуть действующий режим смешивания в виде канонической строки. */
FVM_Result blend_get(FVM_Context *, FVM_Object *clip, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *state = 0;
    if (fvm_movieclip_storage::state(clip, state) != FVM_OK)
    {
        return FVM_OK;
    }
    const Properties::const_iterator stored = state->properties.find(blend_key);
    const unsigned int mode =
        stored == state->properties.end() ? (unsigned int)FVM_BLEND_NORMAL : blend_mode(stored->second);
    return fvm_value_string(out, blend_names[mode - FVM_BLEND_NORMAL]);
}


/* [GC:] EN: Set the same native blend state the renderer uses for authored effects.
 * RU: Установить в нативном состоянии тот же режим, что применяется к эффектам из SWF. */
FVM_Result blend_set(FVM_Context *context, FVM_Object *clip, unsigned int count, const FVM_Value *values,
    FVM_Value *, void *)
{
    FVM_Object *state = 0;
    if (!count || fvm_movieclip_storage::state(clip, state) != FVM_OK)
    {
        return FVM_OK;
    }
    const unsigned int mode = blend_mode(values[0]);
    if (mode == FVM_BLEND_NORMAL)
    {
        state->properties.erase(blend_key);
    }
    else
    {
        state->properties[blend_key] = fvm_movieclip_storage::number(mode);
    }
    return fvm_stage_request_update(context);
}

}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
const char *fvm_movieclip_blend_name(unsigned int mode)
{
    return mode >= FVM_BLEND_NORMAL && mode <= FVM_BLEND_HARDLIGHT ? blend_names[mode - FVM_BLEND_NORMAL] : 0;
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
unsigned int fvm_movieclip_blend_selector(const FVM_Value &value)
{
    if (value.type == FVM_VALUE_STRING)
    {
        const size_t size = fvm_string_size(value);
        for (unsigned int mode = FVM_BLEND_NORMAL; mode <= FVM_BLEND_HARDLIGHT; ++mode)
        {
            const char *name = fvm_movieclip_blend_name(mode);
            if (size == std::strlen(name) && !std::memcmp(value.string, name, size))
            {
                return mode;
            }
        }
    }
    return 0;
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_Result fvm_movieclip_read_blend(FVM_Object &clip, FVM_Value &out)
{
    return blend_get(clip.owner, &clip, 0, 0, &out, 0);
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_Result fvm_movieclip_write_blend(FVM_Object &clip, unsigned int mode)
{
    const FVM_Value value = fvm_movieclip_storage::number(mode);
    return blend_set(clip.owner, &clip, 1, &value, 0, 0);
}


/* [GC:] EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_Result fvm_movieclip_apply_effects(FVM_Object *state, FVM_Object *placement)
{
    static const char *keys[] = {blend_key, "swf_cache"}; /* Optional authored scalar fields. */
    static const unsigned minimum[] = {FVM_BLEND_LAYER, 1}; /* Smallest nontrivial value. */
    static const unsigned maximum[] = {FVM_BLEND_HARDLIGHT, 1}; /* Valid selector bounds. */
    unsigned long scalar[2] = {0, 0};
    bool present[2] = {false, false};
    for (size_t index = 0; index < 2; ++index)
    {
        if (placement->properties.find(keys[index]) != placement->properties.end())
        {
            const FVM_Result result = fvm_movieclip_storage::integer_field(placement, keys[index], maximum[index],
                scalar[index]);
            if (result != FVM_OK)
            {
                return result;
            }
            present[index] = true;
        }
    }
    Properties::const_iterator list = placement->properties.find("swf_filters");
    if (list != placement->properties.end() && list->second.type != FVM_VALUE_NULL &&
        (list->second.type != FVM_VALUE_OBJECT || !list->second.object || list->second.object->owner != state->owner))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t index = 0; index < 2; ++index)
    {
        if (present[index])
        {
            if (scalar[index] < minimum[index])
            {
                state->properties.erase(keys[index]);
            }
            else
            {
                state->properties[keys[index]] = fvm_movieclip_storage::number(scalar[index]);
            }
        }
    }
    if (list != placement->properties.end())
    {
        if (list->second.type == FVM_VALUE_NULL)
        {
            state->properties.erase("swf_filters");
        }
        else
        {
            /* [GC:] Hold the immutable byte snapshot through graph transfer and seek. */
            state->properties["swf_filters"] = list->second;
        }
    }
    return FVM_OK;
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_MovieEffectLayer::~FVM_MovieEffectLayer()
{
    fvm_movie_raster_destroy(owned_);
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_Result FVM_MovieEffectLayer::begin(FVM_Object *state, FVM_RasterSurface *target, bool incompatible,
    FVM_MovieRaster *&recording, const FVM_Affine *viewport, bool drag)
{
    const bool blending = state->properties.find(blend_key) != state->properties.end();
    Properties::const_iterator list = state->properties.find("swf_filters");
    const bool filtered = list != state->properties.end();
    const bool cache_requested = drag || filtered || fvm_clip_cache_requested(state);
    const bool cache_only = !blending && !filtered;
    if (cache_only && (!cache_requested || incompatible))
    {
        return FVM_OK;
    }
    if (incompatible)
    {
        return FVM_UNSUPPORTED;
    }
    if (cache_only && !recording)
    {
        size_t available = FVM_BITMAP_CACHE_KEY_BYTES;
        unsigned records = FVM_BITMAP_CACHE_PREFLIGHT_RECORDS;
        try
        {
            if (!capture_fits(state, available, records))
            {
                return FVM_OK;
            }
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OK;
        }
    }

    unsigned long mode = FVM_BLEND_NORMAL;
    if (blending)
    {
        FVM_Result result = fvm_movieclip_storage::integer_field(state, blend_key, FVM_BLEND_HARDLIGHT, mode);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_detail::vector<FVM_DisplayFilter> parameters;
    FVM_Object *maps[FVM_FILTER_MAX_COUNT] = {0};
    if (filtered)
    {
        FVM_Result result = fvm_clip_filter_values(state, list->second, parameters, maps);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_Context *context = state->owner;
    if (cache_requested && !context->raster_cache)
    {
        context->raster_cache = fvm_raster_cache_create(context->runtime->config.memory_limit_bytes);
    }
    FVM_RasterCache *cache = cache_requested ? context->raster_cache : 0;
    if (cache_only && !cache)
    {
        return FVM_OK;
    }
    FVM_MovieRaster *owner = recording;
    if (!owner)
    {
        if (!target || !target->pixels || !target->width || !target->height || target->stride / 4U < target->width)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        owned_ = fvm_movie_raster_create(target->width, target->height, transparent);
        if (!owned_)
        {
            return cache_only ? FVM_OK : FVM_OUT_OF_MEMORY;
        }
        owner = owned_;
    }
    size_t available = fvm_movie_raster_available(owner);
    for (size_t i = 0; i < parameters.size(); ++i)
    {
        FVM_BitmapState *map = maps[i] ? fvm_bitmap_pixels(maps[i]) : 0;
        if (!map || map->disposed)
        {
            continue;
        }
        FVM_DisplayFilter &filter = parameters[i];
        if (viewport)
        {
            filter.view_scale.x = std::sqrt(viewport->xx * viewport->xx + viewport->yx * viewport->yx);
            filter.view_scale.y = std::sqrt(viewport->xy * viewport->xy + viewport->yy * viewport->yy);
            if (!(filter.view_scale.x > 0 && filter.view_scale.x <= FVM_DISPLACEMENT_MAX_SIDE &&
                  filter.view_scale.y > 0 && filter.view_scale.y <= FVM_DISPLACEMENT_MAX_SIDE))
            {
                continue;
            }
        }
        if (map->pixels.size() > available)
        {
            return FVM_OUT_OF_MEMORY;
        }
        filter.map_width = map->width;
        filter.map_height = map->height;
        filter.map_pixels = map->pixels;
        available -= map->pixels.size();
    }
    FVM_MovieRaster *group = 0;
    const FVM_Result result = fvm_movie_raster_effect(owner, (unsigned)mode, parameters, &group, cache, cache_only);
    if (result == FVM_OK)
    {
        recording = group;
    }
    else if (cache_only && result == FVM_OUT_OF_MEMORY)
    {
        fvm_movie_raster_destroy(owned_);
        owned_ = 0;
        return FVM_OK;
    }
    return result;
}


namespace
{
/* EN: Borrow the owner work scope; sample indices describe the grid but only
 * its admitted operation count contributes to this charge.
 * RU: Заимствовать бюджет владельца; номера отсчётов описывают сетку,
 * но в учёт входит только число допущенных команд. */
FVM_Result owner_shader_sample(void *opaque, size_t, size_t, size_t operations)
{
    return fvm_pbj_owner_sample(opaque, operations);
}
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_Result fvm_movieclip_composite_owner(FVM_Context *context, FVM_MovieRaster *job,
    FVM_RasterSurface *target)
{
    FVM_ExecutionWorkScope work(context);
    FVM_RasterShaderPoll poll(0, &work);
    poll.prepare_callback = fvm_pbj_owner_prepare;
    poll.sample_work = owner_shader_sample;
    return fvm_movie_raster_composite(job, target, &poll);
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_Result FVM_MovieEffectLayer::finish(FVM_Context *context, FVM_RasterSurface *target)
{
    return owned_ ? fvm_movieclip_composite_owner(context, owned_, target) : FVM_OK;
}


/* [GC:] EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
void fvm_movieclip_bind_blend_mode(FVM_Object *prototype)
{
    FVM_AccessorEntry entry;
    entry.getter = blend_get;
    entry.setter = blend_set;
    prototype->accessors["blendMode"] = entry;
    prototype->attributes["blendMode"] = FVM_PROPERTY_BUILTIN_FLAGS | blend_version;
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
unsigned long fvm_movie_effect_callback_id(FVM_NativeFunction callback)
{
    return callback == blend_get ? get_blend_callback : callback == blend_set ? set_blend_callback :
        fvm_clip_filter_callback_id(callback);
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_NativeFunction fvm_movie_effect_callback_from_id(unsigned long id)
{
    return id == get_blend_callback ? blend_get : id == set_blend_callback ? blend_set :
        fvm_clip_filter_callback_from_id(id);
}
