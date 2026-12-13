/* Copyright (c) 2026 bhgv
 * EN: Read PlaceObject and removal records and normalize display fields for the timeline.
 * RU: Чтение PlaceObject и записей удаления с приведением полей к общей шкале.
 */
#include "placement.hpp"
#include "format_constants.h"
#include "display_filters.hpp"


/* EN: Validate optional effects from reader and retain exact filter bytes from source.
 * RU: Проверить дополнительные эффекты и сохранить проверенные байты списка фильтров. */
static FVM_Result read_effects(const unsigned char *source, FVM_SWFReader &reader, unsigned int flags,
    FVM_SWFPlacement &out)
{
    out.effect_flags = flags;
    if (flags & FVM_SWF_PLACE3_FILTERS)
    {
        const size_t start = reader.position();
        fvm_detail::vector<FVM_DisplayFilter> checked;
        FVM_Result result = fvm_swf_read_filters(reader, checked);
        if (result != FVM_OK)
        {
            return result;
        }
        if (reader.position() - start > FVM_FILTER_MAX_LIST_BYTES)
        {
            return FVM_UNSUPPORTED;
        }
        out.filter_wire.assign(source + start, source + reader.position());
    }
    if (flags & FVM_SWF_PLACE3_BLEND)
    {
        out.blend_mode = (unsigned int)reader.integer(1);
        if (out.blend_mode > FVM_BLEND_HARDLIGHT)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (flags & FVM_SWF_PLACE3_BITMAP_CACHE)
    {
        out.cache_bitmap = reader.integer(1) != 0;
    }
    return reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Borrow the dictionary and require a previously declared visual symbol.
 * RU: Заимствовать словарь и проверить наличие объявленного визуального ресурса. */
static bool visual_character(const fvm_detail::map<unsigned long, bool> &known, unsigned int character)
{
    const fvm_detail::map<unsigned long, bool>::const_iterator candidate = known.find(character);
    return candidate != known.end() && candidate->second;
}


/* EN/RU: See placement.hpp. / См. placement.hpp. */
FVM_Result fvm_swf_read_placement(const unsigned char *source, size_t offset, size_t size, unsigned tag, unsigned version,
    const fvm_detail::map<unsigned long, bool> &known, bool avm2, FVM_SWFPlacement &out)
{
    const unsigned char *bytes = source + offset;
    FVM_SWFReader reader(bytes, size);
    out.tag = tag;
    if (tag == FVM_SWF_TAG_REMOVE_OBJECT || tag == FVM_SWF_TAG_REMOVE_OBJECT2)
    {
        if (tag == FVM_SWF_TAG_REMOVE_OBJECT)
        {
            out.character = (unsigned int)reader.integer(2);
        }
        out.depth = (unsigned int)reader.integer(2);
        return reader.finished() && (out.depth || avm2) &&
            (tag == FVM_SWF_TAG_REMOVE_OBJECT2 || visual_character(known, out.character)) ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (tag == FVM_SWF_TAG_PLACE_OBJECT)
    {
        out.flags = FVM_SWF_PLACE_CHARACTER | FVM_SWF_PLACE_MATRIX;
        out.character = (unsigned int)reader.integer(2);
        out.depth = (unsigned int)reader.integer(2);
        if (!fvm_swf_read_matrix(reader, out.matrix))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!reader.finished())
        {
            out.flags |= FVM_SWF_PLACE_COLOR;
            if (!fvm_swf_read_color(reader, false, out.color))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    else
    {
        const bool extended = tag == FVM_SWF_TAG_PLACE_OBJECT3;
        if (version < (extended ? FVM_SWF_VERSION_8 : FVM_SWF_VERSION_3))
        {
            return FVM_INVALID_ARGUMENT;
        }
        out.flags = (unsigned int)reader.integer(1);
        const unsigned int effects = extended ? (unsigned int)reader.integer(1) : 0;
        out.depth = (unsigned int)reader.integer(2);
        if (!reader.good() || !(out.flags & (FVM_SWF_PLACE_MOVE | FVM_SWF_PLACE_CHARACTER)) ||
            (effects & FVM_SWF_PLACE3_RESERVED))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (effects & (FVM_SWF_PLACE3_CLASS | FVM_SWF_PLACE3_IMAGE))
        {
            return FVM_UNSUPPORTED;
        }
        if (out.flags & FVM_SWF_PLACE_CHARACTER)
        {
            out.character = (unsigned int)reader.integer(2);
        }
        if ((out.flags & FVM_SWF_PLACE_MATRIX) && !fvm_swf_read_matrix(reader, out.matrix))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if ((out.flags & FVM_SWF_PLACE_COLOR) && !fvm_swf_read_color(reader, true, out.color))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (out.flags & FVM_SWF_PLACE_RATIO)
        {
            out.ratio = (unsigned int)reader.integer(2);
        }
        if ((out.flags & FVM_SWF_PLACE_NAME) && !reader.string(out.name))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (out.flags & FVM_SWF_PLACE_HAS_CLIP_DEPTH)
        {
            out.clip_depth = (unsigned int)reader.integer(2);
            if (!reader.good() || (out.clip_depth && out.clip_depth <= out.depth))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        FVM_Result status = read_effects(bytes, reader, effects, out);
        if (status != FVM_OK)
        {
            return status;
        }
        if (out.flags & FVM_SWF_PLACE_HAS_CLIP_ACTIONS)
        {
            status = fvm_swf_read_clip_actions(reader, source, offset, version, out.events);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        out.tag = FVM_SWF_TAG_PLACE_OBJECT2;
    }
    return reader.finished() && (out.depth || avm2) &&
        (!(out.flags & FVM_SWF_PLACE_CHARACTER) || visual_character(known, out.character)) ? FVM_OK : FVM_INVALID_ARGUMENT;
}
