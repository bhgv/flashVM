/* Copyright (c) 2026 bhgv
 * EN: Import device and outline TextField templates with authored geometry and layout.
 * RU: Импорт полей с системными и встроенными шрифтами, геометрией и раскладкой.
 */
#include "edit_text.hpp"
#include "font.hpp"
#include "geometry.hpp"
#include "outline_face.hpp"
#include "retained_bytes.hpp"
#include "timeline.hpp"
#include "../core/runtime.hpp"
#include "flashvm/utf8.h"
#include "flashvm/standard_text.h"
#include "../standard/text_constants.h"


/* EN/RU: See edit_text.hpp. / См. edit_text.hpp. */
FVM_Result fvm_swf_read_edit_text(const unsigned char *bytes, size_t size, unsigned int version,
    const FVM_SWFTextResources &resources, FVM_SWFEditText &out)
{
    FVM_SWFReader reader(bytes, size);
    out.id = (unsigned int)reader.integer(2);
    if (!out.id || !fvm_swf_read_rect(reader, out.bounds))
    {
        return FVM_INVALID_ARGUMENT;
    }
    out.flags = (unsigned int)reader.bits(16);
    if (!reader.good() || (out.flags & FVM_SWF_EDIT_HAS_FONT_CLASS) ||
        ((out.flags & FVM_SWF_EDIT_AUTO_SIZE) && version < FVM_SWF_VERSION_6))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (out.flags & FVM_SWF_EDIT_HAS_FONT)
    {
        out.font_id = (unsigned int)reader.integer(2);
        const fvm_detail::map<unsigned long, FVM_SWFFont>::const_iterator font = resources.fonts.find(out.font_id);
        if (!out.font_id || (font != resources.fonts.end() && (font->second.tag == FVM_SWF_TAG_DEFINE_FONT ||
            font->second.tag == FVM_SWF_TAG_DEFINE_FONT4)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (font != resources.fonts.end())
        {
            out.font = font->second.name;
        }
        out.size = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
    }
    if (out.flags & FVM_SWF_EDIT_HAS_COLOR)
    {
        const unsigned long red = reader.integer(1);
        const unsigned long green = reader.integer(1);
        const unsigned long blue = reader.integer(1);
        out.rgb = (red << 16) | (green << 8) | blue;
        out.opacity = (unsigned int)reader.integer(1);
    }
    if (out.flags & FVM_SWF_EDIT_HAS_MAX_LENGTH)
    {
        out.max_chars = (unsigned int)reader.integer(2);
    }
    if (out.flags & FVM_SWF_EDIT_HAS_LAYOUT)
    {
        out.alignment = (unsigned int)reader.integer(1);
        out.left_margin = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
        out.right_margin = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
        out.indent = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
        out.leading = reader.signed_integer16() / (double)FVM_SWF_TWIPS_PER_PIXEL;
    }
    if (!reader.string(out.variable) ||
        ((out.flags & FVM_SWF_EDIT_HAS_TEXT) && !reader.string(out.initial_text)) || !reader.finished() ||
        out.alignment > FVM_SWF_EDIT_LAYOUT_ALIGN_JUSTIFY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if ((out.flags & FVM_SWF_EDIT_USE_OUTLINES) && !out.font_id)
    {
        return FVM_UNSUPPORTED;
    }
    size_t characters = 0;
    if (out.initial_text.size() > FVM_TEXT_FIELD_MAX_BYTES ||
        fvm_utf8_validate(out.initial_text.c_str(), out.initial_text.size(), &characters) != FVM_UTF8_OK ||
        characters > FVM_TEXT_FIELD_MAX_SCALARS)
    {
        return FVM_UNSUPPORTED;
    }
    return FVM_OK;
}


/* [GC:] EN: Add a counted string to an unpublished template through the VM's owned value path.
 * RU: Добавить строку заданной длины в неопубликованный шаблон через владение VM. */
static FVM_Result store_string(FVM_Context *context, FVM_Object *record, const char *key,
    const fvm_detail::string &text)
{
    FVM_Value value;
    FVM_Result result = fvm_value_string_bytes(&value, text.c_str(), text.size());
    return result == FVM_OK ? fvm_object_set(context, record, key, &value) : result;
}


/* [GC:] EN: Store a counted map of the face's native character codes for AS3 Font.
 * RU: Сохранить карту кодов символов шрифта для Font в AS3. */
static FVM_Result store_coverage(FVM_Context *context, FVM_Object *face, const FVM_SWFFont &font)
{
    size_t extent = 0;
    for (size_t i = 0; i < font.codes.size(); ++i)
    {
        const size_t byte = font.codes[i] / FVM_TEXT_OUTLINE_BITS_PER_BYTE;
        if (font.codes[i] >= FVM_TEXT_OUTLINE_CODE_COUNT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (byte >= extent)
        {
            extent = byte + 1;
        }
    }
    fvm_detail::vector<char> coverage(extent);
    for (size_t i = 0; i < font.codes.size(); ++i)
    {
        const unsigned int code = font.codes[i];
        const size_t byte = code / FVM_TEXT_OUTLINE_BITS_PER_BYTE;
        const unsigned mask = 1U << (code % FVM_TEXT_OUTLINE_BITS_PER_BYTE);
        coverage[byte] = static_cast<char>(static_cast<unsigned char>(coverage[byte]) | mask);
    }
    FVM_Value map, layout;
    const FVM_Result status = fvm_value_string_bytes(&map, extent ? coverage.begin() : "", extent);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_boolean(&layout, (font.flags & FVM_SWF_FONT_HAS_LAYOUT) != 0);
    face->properties[FVM_TEXT_OUTLINE_LAYOUT_KEY] = layout;
    return fvm_object_set(context, face, FVM_TEXT_OUTLINE_COVERAGE_KEY, &map);
}


/* [GC:] EN/RU: See edit_text.hpp. / См. edit_text.hpp. */
FVM_Result fvm_swf_build_outline_face(FVM_Context *context, const FVM_SWFFont &font, FVM_Object **out)
{
    fvm_detail::vector<unsigned char> bytes;
    FVM_Result result = fvm_swf_outline_face(font, bytes);
    FVM_Object *face = 0;
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &face);
    }
    if (result == FVM_OK)
    {
        result = fvm_swf::store_block(context, face, 0, bytes.begin(), bytes.size());
    }
    if (result == FVM_OK)
    {
        result = store_string(context, face, "name", font.name.empty() ? fvm_detail::string("_sans") : font.name);
    }
    if (result == FVM_OK)
    {
        result = store_coverage(context, face, font);
    }
    if (result == FVM_OK)
    {
        FVM_Value variant;
        fvm_value_number(&variant, (font.flags & FVM_SWF_FONT_BOLD ? FVM_TEXT_FONT_BOLD : 0U) |
            (font.flags & FVM_SWF_FONT_ITALIC ? FVM_TEXT_FONT_ITALIC : 0U));
        face->properties["variant"] = variant;
        *out = face;
    }
    return result;
}


/* [GC:] EN/RU: See edit_text.hpp. / См. edit_text.hpp. */
FVM_Result fvm_swf_build_font_catalog(FVM_Context *context, const FVM_SWFTextResources &resources,
    const fvm_detail::vector<fvm_swf::ImportedSymbol> &imports, FVM_Object **out)
{
    FVM_Object *catalog = 0;
    for (size_t i = 0; i < imports.size(); ++i)
    {
        if (!imports[i].font)
        {
            continue;
        }
        if (!catalog)
        {
            const FVM_Result result = fvm_object_create(context, &catalog);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        catalog->indexed[imports[i].local.id] = fvm_swf::managed(imports[i].definition);
    }
    for (fvm_detail::map<unsigned long, FVM_SWFFont>::const_iterator i = resources.fonts.begin();
         i != resources.fonts.end(); ++i)
    {
        if (i->second.glyphs.empty() || i->second.tag == FVM_SWF_TAG_DEFINE_FONT)
        {
            continue;
        }
        FVM_Object *face = 0;
        FVM_Result result = fvm_swf_build_outline_face(context, i->second, &face);
        if (result == FVM_UNSUPPORTED)
        {
            continue; /* Static contour rendering has its own wider path representation. */
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!catalog)
        {
            result = fvm_object_create(context, &catalog);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        catalog->indexed[i->first] = fvm_swf::managed(face);
    }
    if (catalog)
    {
        FVM_SWFFont empty;
        empty.tag = FVM_SWF_TAG_DEFINE_FONT2;
        empty.glyphs.resize(1);
        empty.codes.push_back(0);
        empty.flags = FVM_SWF_FONT_HAS_LAYOUT;
        empty.advances.push_back(0);
        FVM_Object *face = 0;
        const FVM_Result result = fvm_swf_build_outline_face(context, empty, &face);
        if (result != FVM_OK)
        {
            return result;
        }
        catalog->properties[FVM_TEXT_CATALOG_MISSING_KEY] = fvm_swf::managed(face);
    }
    *out = catalog;
    return FVM_OK;
}


/* [GC:] EN/RU: See edit_text.hpp. / См. edit_text.hpp. */
FVM_Result fvm_swf_build_edit_text(FVM_Context *context, const FVM_SWFEditText &text, FVM_Object *face,
    FVM_Object **out)
{
    FVM_Object *symbol = 0, *frames = 0, *field = 0;
    FVM_Result result = fvm_object_create(context, &symbol);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &frames);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &field);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value value;
    fvm_value_number(&value, text.id);
    symbol->properties["id"] = value;
    fvm_value_number(&value, 1);
    symbol->properties["total"] = value;
    symbol->properties["frames"] = fvm_swf::managed(frames);
    symbol->properties["edit_text"] = fvm_swf::managed(field);
    if (face && (text.flags & FVM_SWF_EDIT_USE_OUTLINES))
    {
        field->properties["outline_face"] = fvm_swf::managed(face);
    }

    const char *const keys[] = {"flags", "alignment", "color", "_x", "_y", "_width", "_height",
        "size", "leftMargin", "rightMargin", "indent", "leading", "maxChars", "opacity"};
    const double values[] = {double(text.flags), double(text.alignment), double(text.rgb),
        text.bounds.x_min, text.bounds.y_min, text.bounds.x_max - text.bounds.x_min, text.bounds.y_max - text.bounds.y_min,
        text.size, text.left_margin, text.right_margin, text.indent, text.leading, double(text.max_chars),
        double(text.opacity)};
    for (size_t index = 0; index < sizeof(values) / sizeof(values[0]); ++index)
    {
        fvm_value_number(&value, values[index]);
        field->properties[keys[index]] = value;
    }
    if (face && text.font.empty())
    {
        const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator name = face->properties.find("name");
        if (name == face->properties.end() || name->second.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
        field->properties["font"] = name->second;
    }
    else
    {
        result = store_string(context, field, "font", text.font);
    }
    if (result == FVM_OK)
    {
        result = store_string(context, field, "text", text.initial_text);
    }
    if (result == FVM_OK)
    {
        result = store_string(context, field, "variable", text.variable);
    }
    if (result == FVM_OK)
    {
        *out = symbol;
    }
    return result;
}
