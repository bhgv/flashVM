/* Copyright (c) 2026 bhgv
 * EN: Reflect the formatting of a counted HTML text range in TextFormat.
 * RU: Отразить оформление диапазона текста HTML в TextFormat.
 */

namespace
{


/* [GC:] EN: Set a format property to its common value or null for a mixed range.
 * RU: Записать общее значение свойства формата либо null при смешанном значении. */
void report_style(FVM_Object *format, const char *name, FVM_Value value, bool mixed)
{
    if (mixed)
    {
        value.type = FVM_VALUE_NULL;
    }
    format->properties[name] = value;
}


/* EN: Convert the formatting flags represented by the resident font variant.
 * RU: Преобразовать признак начертания в логическое свойство оформления. */
FVM_Value style_flag(unsigned int variant, unsigned int bit)
{
    FVM_Value value;
    fvm_value_boolean(&value, (variant & bit) != 0);
    return value;
}
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_format(FVM_Object *field, size_t bytes, size_t first, size_t last, unsigned long rgb,
    bool underline, double size, FVM_Object *format)
{
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    FVM_Result result = fvm_text_html_runs(field, bytes, runs);
    if (result != FVM_OK || runs.empty())
    {
        return result;
    }
    const FVM_Value inherited_font = format->properties.find("font")->second;
    const fvm_detail::string inherited(inherited_font.string, fvm_string_size(inherited_font));
    const unsigned int inherited_variant =
        (format->properties.find("bold")->second.boolean ? FVM_TEXT_FONT_BOLD : 0U) |
        (format->properties.find("italic")->second.boolean ? FVM_TEXT_FONT_ITALIC : 0U);
    bool found = false, mixed_color = false, mixed_underline = false, mixed_size = false, mixed_face = false;
    unsigned long color = rgb;
    bool decoration = underline;
    double measured_size = size;
    const fvm_detail::string *family = &inherited;
    unsigned int variant = inherited_variant, mixed_variant = 0;
    for (size_t i = 0; i < runs.size() && runs[i].first < last; ++i)
    {
        const FVM_TextHTMLRun &part = runs[i];
        if (part.last <= first)
        {
            continue;
        }
        const unsigned long effective = part.rgb == FVM_TEXT_HTML_DEFAULT_RGB ? rgb : part.rgb;
        const bool decorated = fvm_text_range_underlined(part.underline, underline);
        const double effective_size = part.size ? part.size : size;
        const fvm_detail::string &face = part.face.empty() ? inherited : part.face;
        const unsigned int effective_variant = inherited_variant | part.variant;
        if (found)
        {
            mixed_color = mixed_color || color != effective;
            mixed_underline = mixed_underline || decoration != decorated;
            mixed_size = mixed_size || measured_size != effective_size;
            mixed_face = mixed_face || *family != face;
            mixed_variant |= variant ^ effective_variant;
        }
        else
        {
            found = true;
            color = effective;
            decoration = decorated;
            measured_size = effective_size;
            family = &face;
            variant = effective_variant;
        }
    }
    if (found)
    {
        FVM_Value name = inherited_font;
        if (!mixed_face && *family != inherited)
        {
            result = fvm_text_owned_bytes(field->owner, family->c_str(), family->size(), name);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        report_style(format, "color", fvm_movieclip_storage::number(color), mixed_color);
        FVM_Value underlined;
        fvm_value_boolean(&underlined, decoration);
        report_style(format, "underline", underlined, mixed_underline);
        report_style(format, "size", fvm_movieclip_storage::number(measured_size), mixed_size);
        report_style(format, "font", name, mixed_face);
        report_style(format, "bold", style_flag(variant, FVM_TEXT_FONT_BOLD), (mixed_variant & FVM_TEXT_FONT_BOLD) != 0);
        report_style(format, "italic", style_flag(variant, FVM_TEXT_FONT_ITALIC), (mixed_variant & FVM_TEXT_FONT_ITALIC) != 0);
    }
    return FVM_OK;
}
