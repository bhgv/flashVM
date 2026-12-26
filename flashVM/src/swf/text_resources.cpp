/* Copyright (c) 2026 bhgv
 * EN: Register authored text dictionaries at the same boundary as other SWF characters.
 * RU: Регистрация встроенных текстовых ресурсов вместе с остальными символами SWF.
 */
#include "timeline.hpp"
#include "font.hpp"
#include "../core/runtime.hpp"
#include "../standard/text_constants.h"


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
        case FVM_SWF_TAG_DEFINE_FONT_NAME:
            return FVM_SWF_VERSION_9;
        case FVM_SWF_TAG_DEFINE_FONT4:
            return FVM_SWF_VERSION_10;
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
        case FVM_SWF_TAG_DEFINE_FONT4:
        {
            /* EN: Reserve the ID for FontName, but keep CFF out of legacy glyph runs.
             * Validate the borrowed bytes before committing the library.
             * RU: Сохранить ID для FontName, исключив CFF из старых глифов.
             * Проверить заимствованные байты до публикации библиотеки. */
            if (size < 5)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const unsigned int id = bytes[0] | (static_cast<unsigned int>(bytes[1]) << 8);
            if (!id || known.find(id) != known.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_SWFFont &font = resources.fonts[id];
            font.id = id;
            font.tag = tag;
            const FVM_SWFTextWire record = {bytes, size, tag};
            resources.font_records[id] = record;
            known[id] = false;
            return FVM_OK;
        }
        case FVM_SWF_TAG_DEFINE_FONT_INFO:
        case FVM_SWF_TAG_DEFINE_FONT_INFO2:
        case FVM_SWF_TAG_DEFINE_FONT_ALIGN_ZONES:
        case FVM_SWF_TAG_DEFINE_FONT_NAME:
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
            bool deferred;
            const FVM_Result result = fvm_swf_read_static_text(bytes, size, tag, resources, shape, &deferred);
            if (result != FVM_OK)
            {
                return result;
            }
            if (known.find(shape.id) != known.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (deferred)
            {
                const FVM_SWFTextWire record = {bytes, size, tag};
                resources.deferred_text.push_back(record);
            }
            else
            {
                shapes.push_back(shape);
            }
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
            const FVM_SWFTextWire record = {bytes, size, tag};
            resources.font_records[font.id] = record;
            known[font.id] = false;
            return FVM_OK;
        }
    }
}


/* [GC:] EN/RU: See font.hpp. / См. font.hpp. */
void fvm_swf_keep_shared_fonts(const FVM_Object *library, const fvm_detail::vector<fvm_swf::Export> &exports,
    const FVM_SWFTextResources &resources, FVM_SWFSharedFonts &shared)
{
    typedef fvm_detail::map<fvm_detail::string, FVM_Value> Properties;
    const Properties::const_iterator names = library->properties.find(FVM_TEXT_LIBRARY_FONT_EXPORTS_KEY);
    const Properties::const_iterator catalog = library->properties.find(FVM_TEXT_LIBRARY_CATALOG_KEY);
    if (names == library->properties.end() || catalog == library->properties.end())
    {
        return;
    }
    const Properties &linked = names->second.object->properties;
    const fvm_detail::map<unsigned long, FVM_Value> &faces = catalog->second.object->indexed;
    for (size_t i = 0; i < exports.size(); ++i)
    {
        const fvm_swf::Export &entry = exports[i];
        const fvm_detail::map<unsigned long, FVM_SWFTextWire>::const_iterator wire = resources.font_records.find(entry.id);
        if (wire == resources.font_records.end())
        {
            continue;
        }
        const fvm_detail::map<unsigned long, FVM_Value>::const_iterator face = faces.find(entry.id);
        const Properties::const_iterator exported = linked.find(entry.name);
        if (face == faces.end() || exported == linked.end() || face->second.object != exported->second.object)
        {
            continue;
        }
        FVM_SWFSharedFont &font = shared[reinterpret_cast<uintptr_t>(face->second.object)];
        if (font.bytes.empty())
        {
            font.tag = wire->second.tag;
            font.bytes.assign(wire->second.bytes, wire->second.bytes + wire->second.size);
        }
    }
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Result fvm_swf_finish_static_text(const fvm_detail::vector<fvm_swf::ImportedSymbol> &imports,
    const FVM_SWFSharedFonts &shared, FVM_SWFTextResources &resources, fvm_detail::vector<FVM_SWFShape> &shapes)
{
    if (resources.deferred_text.empty())
    {
        return FVM_OK;
    }
    for (size_t i = 0; i < imports.size(); ++i)
    {
        const fvm_swf::ImportedSymbol &alias = imports[i];
        const fvm_detail::map<unsigned long, bool>::const_iterator needed = resources.import_ids.find(alias.local.id);
        if (needed == resources.import_ids.end() || !needed->second)
        {
            continue;
        }
        if (!alias.font)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_SWFSharedFonts::const_iterator raw = shared.find(reinterpret_cast<uintptr_t>(alias.definition));
        if (raw == shared.end())
        {
            return FVM_UNSUPPORTED;
        }
        FVM_SWFFont font;
        const FVM_Result result = fvm_swf_read_font(raw->second.bytes.begin(), raw->second.bytes.size(),
            raw->second.tag, resources, font);
        if (result != FVM_OK)
        {
            return result;
        }
        resources.imported_fonts[alias.local.id].take(font);
    }
    for (size_t i = 0; i < resources.deferred_text.size(); ++i)
    {
        const FVM_SWFTextWire &record = resources.deferred_text[i];
        FVM_SWFShape shape;
        const FVM_Result result = fvm_swf_read_static_text(record.bytes, record.size, record.tag, resources, shape);
        if (result != FVM_OK)
        {
            return result;
        }
        shapes.push_back(shape);
    }
    return FVM_OK;
}
