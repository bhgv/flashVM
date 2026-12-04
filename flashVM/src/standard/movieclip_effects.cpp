/* Copyright (c) 2026 bhgv
 * EN: Retain authored effects on the timeline and copy them for raster playback.
 * RU: Хранение эффектов на шкале и их копирование для растрового вывода.
 */
#include "movieclip_effects.hpp"
#include "clip_filters.hpp"
#include "bitmap_state.hpp"
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"
#include "flashvm/property.h"
#include <cmath>
#include <cstring>

namespace
{
using fvm_movieclip_storage::Properties;

const char *const blend_names[] = { /* Canonical ActionScript names in SWF selector order. */
    "normal", "layer", "multiply", "screen", "lighten", "darken", "difference", "add",
    "subtract", "invert", "alpha", "erase", "overlay", "hardlight"};
const char blend_key[] = "swf_blend";            /* Shared authored and script render state. */
const unsigned int blend_version = 0x1000U;     /* AVM1 property visibility starting in SWF8. */
const unsigned long get_blend_callback = 4971U; /* Stable native callback ID for graph encoding. */
const unsigned long set_blend_callback = 4972U; /* Stable native callback ID for graph encoding. */


/* EN: Select a blend mode for a Number or String value, falling back to normal.
 * RU: Выбрать режим смешивания по числу или строке, иначе использовать normal. */
unsigned int blend_mode(const FVM_Value &value)
{
    if (value.type == FVM_VALUE_STRING)
    {
        const size_t size = fvm_string_size(value);
        for (unsigned int mode = FVM_BLEND_NORMAL; mode <= FVM_BLEND_HARDLIGHT; ++mode)
        {
            const char *name = blend_names[mode - FVM_BLEND_NORMAL];
            if (size == std::strlen(name) && !std::memcmp(value.string, name, size))
            {
                return mode;
            }
        }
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
    FVM_MovieRaster *&recording, const FVM_Affine *viewport)
{
    const bool blending = state->properties.find(blend_key) != state->properties.end();
    Properties::const_iterator list = state->properties.find("swf_filters");
    if (!blending && list == state->properties.end())
    {
        return FVM_OK;
    }
    if (incompatible)
    {
        return FVM_UNSUPPORTED;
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
    if (list != state->properties.end())
    {
        FVM_Result result = fvm_clip_filter_values(state, list->second, parameters, maps);
        if (result != FVM_OK)
        {
            return result;
        }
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
            return FVM_OUT_OF_MEMORY;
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
    return fvm_movie_raster_effect(owner, (unsigned)mode, parameters, &recording);
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_Result FVM_MovieEffectLayer::finish(FVM_RasterSurface *target)
{
    return owned_ ? fvm_movie_raster_composite(owned_, target) : FVM_OK;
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
