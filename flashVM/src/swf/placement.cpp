/* Copyright (c) 2026 bhgv
 * EN: Read PlaceObject and removal records and normalize display fields for the timeline.
 * RU: Чтение PlaceObject и записей удаления с приведением полей к общей шкале.
 */
#include "placement.hpp"
#include "format_constants.h"


/* EN: Consume the supported extended fields at the reader's current position.
 * Normal composition and an empty filter list use the existing render path.
 * The cache hint has no effect on a scene drawn with ordinary composition.
 * RU: Прочитать поддерживаемые поля расширения с текущей позиции. Обычная
 * композиция и пустой список фильтров используют существующую отрисовку.
 * Подсказка кэширования не влияет на отрисовку обычной композиции. */
static FVM_Result read_effects(FVM_SWFReader &reader, unsigned int flags)
{
    if ((flags & FVM_SWF_PLACE3_FILTERS) && reader.integer(1))
    {
        return FVM_UNSUPPORTED;
    }
    if (flags & FVM_SWF_PLACE3_BLEND)
    {
        const unsigned long mode = reader.integer(1);
        if (mode > FVM_SWF_PLACE3_BLEND_LAST)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (mode > FVM_SWF_PLACE3_BLEND_NORMAL)
        {
            return FVM_UNSUPPORTED;
        }
    }
    if (flags & FVM_SWF_PLACE3_BITMAP_CACHE)
    {
        reader.integer(1);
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
FVM_Result fvm_swf_read_placement(const unsigned char *bytes, size_t size, unsigned int tag, unsigned int version,
    const fvm_detail::map<unsigned long, bool> &known, FVM_SWFPlacement &out)
{
    FVM_SWFReader reader(bytes, size);
    out.tag = tag;
    if (tag == FVM_SWF_TAG_REMOVE_OBJECT || tag == FVM_SWF_TAG_REMOVE_OBJECT2)
    {
        if (tag == FVM_SWF_TAG_REMOVE_OBJECT)
        {
            out.character = (unsigned int)reader.integer(2);
        }
        out.depth = (unsigned int)reader.integer(2);
        return reader.finished() && out.depth &&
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
        FVM_Result status = read_effects(reader, effects);
        if (status != FVM_OK)
        {
            return status;
        }
        if (out.flags & FVM_SWF_PLACE_HAS_CLIP_ACTIONS)
        {
            status = fvm_swf_read_clip_actions(reader, bytes, version, out.events);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        out.tag = FVM_SWF_TAG_PLACE_OBJECT2;
    }
    return reader.finished() && out.depth &&
        (!(out.flags & FVM_SWF_PLACE_CHARACTER) || visual_character(known, out.character)) ? FVM_OK : FVM_INVALID_ARGUMENT;
}
