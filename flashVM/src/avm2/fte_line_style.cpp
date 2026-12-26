/* Copyright (c) 2026 bhgv
 * [GC:] EN: Reject unsupported formatting before composing or allocating a line.
 * RU: Отклонить неподдерживаемое форматирование до компоновки и выделения строки.
 */
#include "fte_line_style.hpp"
#include "content_storage.hpp"
#include "element_format.hpp"
#include "font_description.hpp"
#include "core_members.hpp"
#include "flashvm/font.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* EN: Read a borrowed property from the trusted, rooted format.
 * RU: Заимствовать свойство проверенного удерживаемого формата. */
FVM_Value property(FVM_Object &format, const char *name)
{
    FVM_Value key, value;
    fvm_value_string(&key, name);
    fvm_value_undefined(&value);
    read_element_format(format, key, value);
    return value;
}


/* EN: Read a borrowed font selector, never invoke guest property hooks.
 * RU: Заимствовать селектор шрифта, не вызывая гостевые обработчики свойств. */
FVM_Value selector(FVM_Object &description, const char *name)
{
    FVM_Value key, value;
    fvm_value_string(&key, name);
    fvm_value_undefined(&value);
    read_description(description, key, value);
    return value;
}


/* EN: Match the admitted geometry and language-independent default selectors.
 * RU: Проверить допущенную геометрию и значения селекторов по умолчанию. */
bool simple_geometry(FVM_Object &format)
{
    const FVM_Value rotation = property(format, "textRotation");
    return (core_name(rotation, "auto") || core_name(rotation, "rotate0")) &&
        core_name(property(format, "dominantBaseline"), "roman") &&
        core_name(property(format, "alignmentBaseline"), "useDominantBaseline") &&
        property(format, "baselineShift").number == 0 &&
        property(format, "trackingRight").number == 0 &&
        property(format, "trackingLeft").number == 0 &&
        core_name(property(format, "breakOpportunity"), "auto") &&
        core_name(property(format, "digitCase"), "default") &&
        core_name(property(format, "digitWidth"), "default") &&
        core_name(property(format, "typographicCase"), "default");
}
}


/* EN/RU: Contract in fte_line_style.hpp. / Контракт в fte_line_style.hpp. */
FVM_Result fte_line_style(FVM_Context *context, FVM_Object &element, FTELineStyle &style)
{
    const FVM_Value rotation = content_slot(element, Rotation);
    const FVM_Value format_value = content_slot(element, Format);
    if ((!core_name(rotation, "auto") && !core_name(rotation, "rotate0")) ||
        content_slot(element, Mirror).type != FVM_VALUE_NULL ||
        !library_instance(context, format_value, ElementFormatType))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object &format = *format_value.object;
    if (!simple_geometry(format) || !property(format, "locked").boolean)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result status = fvm_fte_font_request(context, &format, &style.face);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object &description = *property(format, "fontDescription").object;
    if (!core_name(selector(description, "renderingMode"), "cff") ||
        !core_name(selector(description, "cffHinting"), "horizontalStem") ||
        !(style.face.pixels > 0 && style.face.pixels <= 4096))
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Value kerning = property(format, "kerning");
    const FVM_Value ligatures = property(format, "ligatureLevel");
    if ((!core_name(kerning, "on") && !core_name(kerning, "off")) ||
        (!core_name(ligatures, "common") && !core_name(ligatures, "none")))
    {
        return FVM_UNSUPPORTED;
    }
    style.flags = (core_name(kerning, "off") ? FVM_FONT_SHAPE_NO_KERNING : 0U) |
        (core_name(ligatures, "none") ? FVM_FONT_SHAPE_NO_OPTIONAL_LIGATURES : 0U);
    const FVM_Value locale = property(format, "locale");
    const size_t size = fvm_value_string_size(&locale);
    if (locale.type != FVM_VALUE_STRING || !locale.string || !size ||
        size >= sizeof(style.language) || std::memchr(locale.string, 0, size))
    {
        return FVM_UNSUPPORTED;
    }
    std::memcpy(style.language, locale.string, size);
    style.language[size] = 0;
    const FVM_Value color = property(format, "color");
    const FVM_Value alpha = property(format, "alpha");
    if (color.type != FVM_VALUE_NUMBER || !(color.number >= 0 && color.number <= 4294967295.0) ||
        alpha.type != FVM_VALUE_NUMBER || !(alpha.number >= 0 && alpha.number <= 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    style.color = static_cast<unsigned long>(color.number) & 0xFFFFFFUL;
    style.alpha = alpha.number;
    return FVM_OK;
}
}
