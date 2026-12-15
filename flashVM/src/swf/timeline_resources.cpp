/* Copyright (c) 2026 bhgv
 * EN: Validate shared shape dictionary references.
 * RU: Проверка общих ссылок фигур на словарь.
 */
#include "timeline.hpp"
#include "button_constants.h"

namespace fvm_swf
{

namespace
{


/* EN: Check one parsed timeline for any attached AVM1 bytecode.
 * RU: Проверить наличие байткода AVM1 в записях одной шкалы. */
bool has_actions(const Timeline &timeline)
{
    if (!timeline.actions.empty() || !timeline.initializers.empty())
    {
        return true;
    }
    for (size_t i = 0; i < timeline.controls.size(); ++i)
    {
        if (!timeline.controls[i].events.empty())
        {
            return true;
        }
    }
    return false;
}
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
bool script_free_artwork(const Timeline &root, const fvm_detail::vector<Timeline> &sprites,
    const FVM_SWFButtonResources &buttons)
{
    if (has_actions(root))
    {
        return false;
    }
    for (size_t i = 0; i < sprites.size(); ++i)
    {
        if (has_actions(sprites[i]))
        {
            return false;
        }
    }
    typedef fvm_detail::map<unsigned long, FVM_SWFButton>::const_iterator Button;
    for (Button i = buttons.buttons.begin(); i != buttons.buttons.end(); ++i)
    {
        if (!i->second.actions.empty())
        {
            return false;
        }
    }
    return true;
}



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
        const fvm_detail::map<unsigned long, bool>::const_iterator external = known.find(paint.bitmap_id);
        if ((!bitmaps || source == bitmaps->size()) && (external == known.end() || !external->second))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
bool extended_resource_tag(unsigned tag)
{
    return tag == FVM_SWF_DEFINE_VIDEO || tag == FVM_SWF_VIDEO_FRAME ||
        tag == FVM_SWF_TAG_DEFINE_MORPH || tag == FVM_SWF_TAG_DEFINE_MORPH2 ||
        tag == FVM_SWF_DEFINE_BUTTON || tag == FVM_SWF_DEFINE_BUTTON_CXFORM ||
        tag == FVM_SWF_DEFINE_BUTTON2 || tag == FVM_SWF_SCALING_GRID ||
        tag == FVM_SWF_TAG_IMPORT_ASSETS || tag == FVM_SWF_TAG_IMPORT_ASSETS2;
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result read_extended_resource(const unsigned char *source, size_t offset, size_t size,
    unsigned tag, unsigned version, bool root, bool avm2, const fvm_detail::vector<FVM_SWFBitmap> *bitmaps,
    fvm_detail::map<unsigned long, bool> &known, FVM_SWFVideos &videos, FVM_SWFMorphs &morphs,
    FVM_SWFButtonResources &buttons, fvm_detail::vector<ImportBatch> &imports)
{
    if (tag == FVM_SWF_DEFINE_VIDEO || tag == FVM_SWF_VIDEO_FRAME)
    {
        return fvm_swf_video_tag(videos, known, source, offset, size, tag, version, root);
    }
    if (!root)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (tag == FVM_SWF_TAG_IMPORT_ASSETS || tag == FVM_SWF_TAG_IMPORT_ASSETS2)
    {
        return read_imports(source + offset, size, tag, version, known, imports);
    }
    if (tag == FVM_SWF_TAG_DEFINE_MORPH || tag == FVM_SWF_TAG_DEFINE_MORPH2)
    {
        const bool extended = tag == FVM_SWF_TAG_DEFINE_MORPH2;
        if (version < (extended ? FVM_SWF_VERSION_8 : FVM_SWF_VERSION_3))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_SWFMorph morph;
        FVM_Result result = fvm_swf_read_morph(source + offset, size, extended, morph);
        if (result == FVM_OK)
        {
            result = validate_shape(version, morph.start, bitmaps, known);
        }
        if (result == FVM_OK)
        {
            morphs.push_back(morph);
            known[morph.start.id] = true;
        }
        return result;
    }
    return fvm_swf_button_tag(buttons, known, source, offset, size, tag, version, avm2);
}
}
