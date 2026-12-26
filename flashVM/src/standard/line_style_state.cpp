/* Copyright (c) 2026 bhgv
 * EN: Shared retained stroke publication for AS1/2, AS3 and native data.
 * RU: Общая публикация обводки для AS1/2, AS3 и нативных данных.
 */
#include "line_style_state.hpp"
#include "line_style_constants.h"
#include "movieclip_storage.hpp"

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Compare counted strings; reject embedded NUL suffixes.
 * RU: Сравнить строки по длине; отвергнуть суффикс после NUL. */
bool matches(const FVM_Value &value, const char *literal)
{
    const size_t length = std::strlen(literal);
    return value.type == FVM_VALUE_STRING && fvm_string_size(value) == length &&
        (!length || std::memcmp(value.string, literal, length) == 0);
}
}


/* EN/RU: See line_style_state.hpp. / См. line_style_state.hpp. */
FVM_Result fvm_line_selector(unsigned index, const FVM_Value &value, FVM_LineStyle &style)
{
    if (index == FVM_LINE_STYLE_SCALE)
    {
        if (matches(value, "none"))
        {
            style.scale = FVM_STROKE_SCALE_NONE;
        }
        else if (matches(value, "horizontal"))
        {
            style.scale = FVM_STROKE_NO_HORIZONTAL_SCALE;
        }
        else if (matches(value, "vertical"))
        {
            style.scale = FVM_STROKE_NO_VERTICAL_SCALE;
        }
        else if (matches(value, "normal"))
        {
            style.scale = FVM_STROKE_SCALE_NORMAL;
        }
        else
        {
            return FVM_UNSUPPORTED;
        }
    }
    else if (index == FVM_LINE_STYLE_CAP)
    {
        if (matches(value, "none"))
        {
            style.cap = FVM_STROKE_CAP_BUTT;
        }
        else if (matches(value, "square"))
        {
            style.cap = FVM_STROKE_CAP_SQUARE;
        }
        else if (matches(value, "round"))
        {
            style.cap = FVM_STROKE_CAP_ROUND;
        }
        else
        {
            return FVM_UNSUPPORTED;
        }
    }
    else if (index == FVM_LINE_STYLE_JOIN)
    {
        if (matches(value, "bevel"))
        {
            style.join = FVM_STROKE_JOIN_BEVEL;
        }
        else if (matches(value, "miter"))
        {
            style.join = FVM_STROKE_JOIN_MITER;
        }
        else if (matches(value, "round"))
        {
            style.join = FVM_STROKE_JOIN_ROUND;
        }
        else
        {
            return FVM_UNSUPPORTED;
        }
    }
    else
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See line_style_state.hpp. / См. line_style_state.hpp. */
void fvm_movieclip_line_style(FVM_Object &data, const FVM_LineStyle &style)
{
    using namespace fvm_movieclip_storage;
    Properties staged = data.properties;
    staged["stroke"] = number(style.enabled ? 1 : 0);
    staged["width"] = number(style.width < 0 ? 0 :
        style.width > FVM_LINE_STYLE_MAX_WIDTH ? FVM_LINE_STYLE_MAX_WIDTH : style.width);
    staged["lineRgb"] = number(style.rgb & 0xffffffUL);
    staged["lineAlpha"] = number(style.alpha < 0 ? 0 : style.alpha > 100 ? 100 : style.alpha);
    staged.erase("lineCap");
    staged.erase("lineJoin");
    staged.erase("lineMiterLimit");
    staged.erase("lineScaleMode");
    staged.erase("linePixelHinting");
    if (style.cap)
    {
        staged["lineCap"] = number(style.cap);
    }
    if (style.join)
    {
        staged["lineJoin"] = number(style.join);
    }
    if (style.join == FVM_STROKE_JOIN_MITER)
    {
        staged["lineMiterLimit"] = number(style.miter < FVM_STROKE_MITER_MIN_LIMIT ?
            FVM_STROKE_MITER_MIN_LIMIT : style.miter > FVM_LINE_STYLE_MAX_MITER ?
            FVM_LINE_STYLE_MAX_MITER : style.miter);
    }
    if (style.scale != FVM_STROKE_SCALE_NORMAL)
    {
        staged["lineScaleMode"] = number(style.scale);
    }
    if (style.hint)
    {
        staged["linePixelHinting"] = number(1);
    }
    /* [GC:] EN: Completed paths keep the old descriptor; only the pen changes.
     * RU: Завершённые пути сохраняют старый стиль; меняется только перо. */
    staged.erase("lineGradient");
    staged.erase("lineBitmap");
    staged["active"] = object(0);
    data.properties.swap(staged);
}
