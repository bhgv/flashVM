/* Copyright (c) 2026 bhgv
 * EN: Register authored text dictionaries at the same boundary as other SWF characters.
 * RU: Регистрация встроенных текстовых ресурсов вместе с остальными символами SWF.
 */
#include "timeline.hpp"
#include "font.hpp"


/* EN: Identify the font/text resource tags handled by the timeline importer.
 * RU: Определить теги шрифтов и текста, обрабатываемые при импорте шкалы. */
unsigned int fvm_swf::text_resource_version(unsigned int tag)
{
    switch (tag)
    {
        case FVM_SWF_TAG_DEFINE_FONT:
        case FVM_SWF_TAG_DEFINE_FONT_INFO:
        case FVM_SWF_TAG_DEFINE_TEXT:
            return FVM_SWF_VERSION_1;
        case FVM_SWF_TAG_DEFINE_TEXT2:
        case FVM_SWF_TAG_DEFINE_FONT2:
            return FVM_SWF_VERSION_3;
        case FVM_SWF_TAG_DEFINE_EDIT_TEXT:
            return FVM_SWF_VERSION_4;
        case FVM_SWF_TAG_DEFINE_FONT_INFO2:
            return FVM_SWF_VERSION_6;
        case FVM_SWF_TAG_DEFINE_FONT3:
        case FVM_SWF_TAG_DEFINE_FONT_ALIGN_ZONES:
        case FVM_SWF_TAG_CSM_TEXT_SETTINGS:
            return FVM_SWF_VERSION_8;
    }
    return 0;
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result fvm_swf::read_text_resource(const unsigned char *bytes, size_t size, unsigned int tag, unsigned int version,
    FVM_SWFTextResources &resources, fvm_detail::vector<FVM_SWFShape> &shapes,
    fvm_detail::map<unsigned long, bool> &known)
{
    switch (tag)
    {
        case FVM_SWF_TAG_DEFINE_FONT_INFO:
        case FVM_SWF_TAG_DEFINE_FONT_INFO2:
        case FVM_SWF_TAG_DEFINE_FONT_ALIGN_ZONES:
            return fvm_swf_read_font_info(bytes, size, tag, resources);
        case FVM_SWF_TAG_CSM_TEXT_SETTINGS:
            return fvm_swf_read_text_settings(bytes, size, resources);
        case FVM_SWF_TAG_DEFINE_EDIT_TEXT:
        {
            FVM_SWFEditText field;
            FVM_Result result = fvm_swf_read_edit_text(bytes, size, version, resources, field);
            if (result != FVM_OK)
            {
                return result;
            }
            if (field.font_id && resources.fonts.find(field.font_id) == resources.fonts.end())
            {
                const fvm_detail::map<unsigned long, bool>::const_iterator linked = known.find(field.font_id);
                if (linked == known.end() || !linked->second)
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            if (known.find(field.id) != known.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            resources.fields[field.id] = field;
            resources.texts[field.id] = true;
            known[field.id] = true;
            return FVM_OK;
        }
        case FVM_SWF_TAG_DEFINE_TEXT:
        case FVM_SWF_TAG_DEFINE_TEXT2:
        {
            FVM_SWFShape shape;
            FVM_Result result = fvm_swf_read_static_text(bytes, size, tag, resources, shape);
            if (result != FVM_OK)
            {
                return result;
            }
            if (known.find(shape.id) != known.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            shapes.push_back(shape);
            known[shape.id] = true;
            resources.texts[shape.id] = true;
            return FVM_OK;
        }
        default:
        {
            FVM_SWFFont font;
            FVM_Result result = fvm_swf_read_font(bytes, size, tag, resources, font);
            if (result != FVM_OK)
            {
                return result;
            }
            if (known.find(font.id) != known.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (version < FVM_SWF_VERSION_8)
            {
                font.pairs.clear();
            }
            FVM_SWFFont &stored = resources.fonts[font.id];
            stored.take(font);
            known[font.id] = false;
            return FVM_OK;
        }
    }
}
