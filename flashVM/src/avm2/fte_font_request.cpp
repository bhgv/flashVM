/* Copyright (c) 2026 bhgv
 * [GC:] EN: One managed face-selector decoder for metrics and FTE line layout.
 * RU: Единое чтение селекторов управляемого шрифта для метрик и строк FTE.
 */
#include "fte_font_request.h"
#include "element_format.hpp"
#include "font_description.hpp"
#include "core_members.hpp"
#include "loader_state.hpp"
#include "flashvm/standard_text.h"


/* EN/RU: Contract in fte_font_request.h. / Контракт в fte_font_request.h. */
extern "C" FVM_Result fvm_fte_font_request(FVM_Context *context, FVM_Object *format,
    FVM_FTEFaceRequest *out)
{
    using namespace fvm_avm2;
    using namespace fvm_movieclip_storage;
    if (!context || !format || !out ||
        !library_instance(context, object(format), ElementFormatType))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value key, font, size, family, weight, posture, lookup;
    fvm_value_string(&key, "fontDescription");
    FVM_Result result = read_element_format(*format, key, font);
    if (result != FVM_OK || !library_instance(context, font, FontDescriptionType))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_string(&key, "fontSize");
    result = read_element_format(*format, key, size);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_string(&key, "fontName");
    result = read_description(*font.object, key, family);
    if (result == FVM_OK)
    {
        fvm_value_string(&key, "fontWeight");
        result = read_description(*font.object, key, weight);
    }
    if (result == FVM_OK)
    {
        fvm_value_string(&key, "fontPosture");
        result = read_description(*font.object, key, posture);
    }
    if (result == FVM_OK)
    {
        fvm_value_string(&key, "fontLookup");
        result = read_description(*font.object, key, lookup);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (size.type != FVM_VALUE_NUMBER || family.type != FVM_VALUE_STRING || !family.string ||
        (!core_name(weight, "normal") && !core_name(weight, "bold")) ||
        (!core_name(posture, "normal") && !core_name(posture, "italic")) ||
        (!core_name(lookup, "device") && !core_name(lookup, "embeddedCFF")))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FTEFaceRequest request;
    request.family = family;
    request.variant = (core_name(weight, "bold") ? FVM_TEXT_FONT_BOLD : 0U) |
        (core_name(posture, "italic") ? FVM_TEXT_FONT_ITALIC : 0U);
    request.embedded = core_name(lookup, "embeddedCFF") ? 1 : 0;
    request.pixels = size.number;
    *out = request;
    return FVM_OK;
}
