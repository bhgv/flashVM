/* Copyright (c) 2026 bhgv
 * EN: Retain authored effects on the timeline and copy them for raster playback.
 * RU: Хранение эффектов на шкале и их копирование для растрового вывода.
 */
#include "movieclip_effects.hpp"
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"
#include "../swf/display_filters.hpp"
#include "../swf/retained_bytes.hpp"

namespace
{
using fvm_movieclip_storage::Properties;
using fvm_movieclip_storage::Slots;


/* [GC:] EN: Decode the retained raw list while the VM owner protects the source strings.
 * RU: Разобрать сохранённый список, пока поток VM удерживает исходную строку. */
FVM_Result filters(FVM_Object *state, const FVM_Value &value, fvm_detail::vector<FVM_DisplayFilter> &out)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != state->owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Slots::const_iterator code = value.object->indexed.find(0);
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
    if (result == FVM_OK && !reader.finished())
    {
        return FVM_INVALID_ARGUMENT;
    }
    return result;
}
}


/* [GC:] EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_Result fvm_movieclip_apply_effects(FVM_Object *state, FVM_Object *placement)
{
    static const char *keys[] = {"swf_blend", "swf_cache"}; /* Optional authored scalar fields. */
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
    FVM_MovieRaster *&recording)
{
    const bool blending = state->properties.find("swf_blend") != state->properties.end();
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
        FVM_Result result = fvm_movieclip_storage::integer_field(state, "swf_blend", FVM_BLEND_HARDLIGHT, mode);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_detail::vector<FVM_DisplayFilter> parameters;
    if (list != state->properties.end())
    {
        FVM_Result result = filters(state, list->second, parameters);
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
    return fvm_movie_raster_effect(owner, (unsigned)mode, parameters, &recording);
}


/* EN/RU: See movieclip_effects.hpp. / См. movieclip_effects.hpp. */
FVM_Result FVM_MovieEffectLayer::finish(FVM_RasterSurface *target)
{
    return owned_ ? fvm_movie_raster_composite(owned_, target) : FVM_OK;
}
