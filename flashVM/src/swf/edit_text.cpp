/* Copyright (c) 2026 bhgv
 * EN: Import plain device-font fields and preserve their authored geometry and layout.
 * RU: Импорт полей с системным шрифтом с сохранением геометрии и раскладки.
 */
#include "edit_text.hpp"
#include "font.hpp"
#include "geometry.hpp"
#include "timeline.hpp"
#include "../core/runtime.hpp"
#include "flashvm/utf8.h"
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
        unsigned int id = (unsigned int)reader.integer(2);
        fvm_detail::map<unsigned long, FVM_SWFFont>::const_iterator font = resources.fonts.find(id);
        if (font == resources.fonts.end() || font->second.tag == FVM_SWF_TAG_DEFINE_FONT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        out.font = font->second.name;
        out.size = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
    }
    unsigned int opacity = 255;
    if (out.flags & FVM_SWF_EDIT_HAS_COLOR)
    {
        const unsigned long red = reader.integer(1);
        const unsigned long green = reader.integer(1);
        const unsigned long blue = reader.integer(1);
        out.rgb = (red << 16) | (green << 8) | blue;
        opacity = (unsigned int)reader.integer(1);
    }
    if (out.flags & FVM_SWF_EDIT_HAS_MAX_LENGTH)
    {
        reader.integer(2);
    }
    if (out.flags & FVM_SWF_EDIT_HAS_LAYOUT)
    {
        out.alignment = (unsigned int)reader.integer(1);
        out.left_margin = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
        out.right_margin = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
        out.indent = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
        out.leading = reader.signed_integer16() / (double)FVM_SWF_TWIPS_PER_PIXEL;
    }
    fvm_detail::string variable;
    if (!reader.string(variable) ||
        ((out.flags & FVM_SWF_EDIT_HAS_TEXT) && !reader.string(out.initial_text)) || !reader.finished() ||
        out.alignment > FVM_SWF_EDIT_LAYOUT_ALIGN_JUSTIFY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int unsupported = FVM_SWF_EDIT_PASSWORD | FVM_SWF_EDIT_BORDER | FVM_SWF_EDIT_HTML |
        FVM_SWF_EDIT_USE_OUTLINES;
    if ((out.flags & unsupported) || !(out.flags & FVM_SWF_EDIT_READ_ONLY) || !variable.empty() || opacity != 255)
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


/* [GC:] EN/RU: See edit_text.hpp. / См. edit_text.hpp. */
FVM_Result fvm_swf_build_edit_text(FVM_Context *context, const FVM_SWFEditText &text, FVM_Object **out)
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

    const char *const keys[] = {"flags", "alignment", "color", "_x", "_y", "_width", "_height",
        "size", "leftMargin", "rightMargin", "indent", "leading"};
    const double values[] = {double(text.flags), double(text.alignment), double(text.rgb),
        text.bounds.x_min, text.bounds.y_min, text.bounds.x_max - text.bounds.x_min, text.bounds.y_max - text.bounds.y_min,
        text.size, text.left_margin, text.right_margin, text.indent, text.leading};
    for (size_t index = 0; index < sizeof(values) / sizeof(values[0]); ++index)
    {
        fvm_value_number(&value, values[index]);
        field->properties[keys[index]] = value;
    }
    result = store_string(context, field, "font", text.font);
    if (result == FVM_OK)
    {
        result = store_string(context, field, "text", text.initial_text);
    }
    if (result == FVM_OK)
    {
        *out = symbol;
    }
    return result;
}
