/* Copyright (c) 2026 bhgv
 * EN: Validate shared shape dictionary references.
 * RU: Проверка общих ссылок фигур на словарь.
 */
#include "timeline.hpp"

namespace fvm_swf
{


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result validate_shape(unsigned version, const FVM_SWFShape &shape,
    const fvm_detail::vector<FVM_SWFBitmap> *bitmaps, const fvm_detail::map<unsigned long, bool> &known)
{
    if (known.find(shape.id) != known.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t index = 0; index < shape.paints.size(); ++index)
    {
        const FVM_SWFShapePaint &paint = shape.paints[index];
        if (!paint.bitmap_type)
        {
            continue;
        }
        if (version < FVM_SWF_VERSION_8 && paint.bitmap_type >= FVM_SWF_FILL_BITMAP_REPEAT_NEAREST)
        {
            return FVM_INVALID_ARGUMENT;
        }
        size_t source = 0;
        while (bitmaps && source < bitmaps->size() && (*bitmaps)[source].id != paint.bitmap_id)
        {
            ++source;
        }
        if (!bitmaps || source == bitmaps->size())
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}
}
