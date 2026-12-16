/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose counted text, styles and display layout through the native text field.
 * RU: Предоставить текст с длиной, стили и раскладку через нативное текстовое поле.
 */
#include "text_field.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "font.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "slot_records.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_construction.hpp"
#include "../standard/text_edit.hpp"
#include "../standard/text_display.hpp"
#include "../standard/text_embedded_font.hpp"
#include "../standard/text_constants.h"
#include "flashvm/property.h"
#include "flashvm/keyboard.h"
#include "flashvm/stage.h"
#include "flashvm/standard_text.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const double DefaultExtent = 100; /* Initial TextField width and height in pixels. */
const unsigned int OptionError = 2008; /* Invalid member of a public enumeration. */
const unsigned int NullArgument = 2007; /* Required operand is null. */
const size_t FormatArguments = 13; /* Formal argument count of TextFormat. */


/* EN: Describe a public property and the corresponding native text binding.
 * RU: Описать публичное свойство и соответствующую нативную привязку текста. */
struct PropertyName
{
    const char *name;   /* Counted AS3 name. */
    const char *native; /* Registered AVM1 storage/accessor name. */
    Type type;         /* Coercion on write, VoidType for a read-only property. */
};


/* EN: Match an AS3 text enum member to its exact Player 9 spelling.
 * RU: Сопоставить текстовую константу AS3 со значением из Player 9. */
struct TextConstant
{
    GlobalNative owner; /* Class declaring this constant. */
    const char *name;   /* Public AS3 identifier. */
    const char *value;  /* Exact Player 9 string value. */
};

const PropertyName Properties[] = {
    {"text", "text", StringType}, {"htmlText", "htmlText", StringType},
    {"wordWrap", "wordWrap", BooleanType}, {"multiline", "multiline", BooleanType},
    {"width", "_width", NumberType}, {"height", "_height", NumberType},
    {"length", "length", VoidType}, {"numLines", 0, VoidType},
    {"textWidth", "textWidth", VoidType}, {"textHeight", "textHeight", VoidType},
    {"type", "type", StringType}, {"displayAsPassword", "password", BooleanType},
    {"autoSize", "autoSize", StringType}, {"embedFonts", "embedFonts", BooleanType},
    {"restrict", "restrict", StringType}, {"maxChars", "maxChars", IntType},
    {"condenseWhite", "condenseWhite", BooleanType}, {"selectable", "selectable", BooleanType},
    {"textColor", "textColor", UIntType}, {"background", "background", BooleanType},
    {"backgroundColor", "backgroundColor", UIntType}, {"border", "border", BooleanType},
    {"borderColor", "borderColor", UIntType}, {"scrollV", "scroll", IntType}, {"scrollH", "hscroll", IntType},
    {"maxScrollV", "maxscroll", VoidType}, {"maxScrollH", "maxhscroll", VoidType},
    {"bottomScrollV", "bottomScroll", VoidType}, {"defaultTextFormat", 0, TextFormatType},
    {"caretIndex", 0, VoidType}, {"selectionBeginIndex", 0, VoidType}, {"selectionEndIndex", 0, VoidType},
    {"alwaysShowSelection", 0, BooleanType}
}; /* Shared native state without duplicated metrics or pixel buffers. */


/* EN: Find a text property by counted name, or null.
 * RU: Найти свойство текста по имени с длиной либо вернуть null. */
const PropertyName *property(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Properties) / sizeof(*Properties); ++i)
    {
        if (core_name(name, Properties[i].name))
        {
            return Properties + i;
        }
    }
    return 0;
}


/* EN: Match an AS3 line method to its native layout operation.
 * RU: Сопоставить метод строки AS3 нативной операции раскладки. */
FVM_TextLineQuery text_line_method(const FVM_Value &name)
{
    if (core_name(name, "getLineText"))
    {
        return FVM_TEXT_LINE_TEXT;
    }
    if (core_name(name, "getLineOffset"))
    {
        return FVM_TEXT_LINE_OFFSET;
    }
    if (core_name(name, "getLineLength"))
    {
        return FVM_TEXT_LINE_LENGTH;
    }
    if (core_name(name, "getFirstCharInParagraph"))
    {
        return FVM_TEXT_PARAGRAPH_START;
    }
    if (core_name(name, "getParagraphLength"))
    {
        return FVM_TEXT_PARAGRAPH_SIZE;
    }
    return core_name(name, "getLineIndexOfChar") ? FVM_TEXT_LINE_INDEX : FVM_TEXT_LINE_COUNT;
}


/* [GC:] EN: Mark a native clip as a text leaf and link its managed field for drawing and input.
 * RU: Пометить клип как текстовый узел и привязать управляемое поле к рисованию и вводу. */
FVM_Result make_text_field(Script &script, FVM_Value &out)
{
    FVM_Context *context = script.context;
    FVM_NativeCallGuard guard(context);
    FVM_Object *clip = 0;
    FVM_Result result = fvm_movieclip_create_symbol(context, script.movie.library, 0, &clip);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, clip);
    FVM_Object *state = clip->resource_result.object;
    FVM_Object *field = 0;
    result = fvm_textfield_create_scoped(context, state, DefaultExtent, DefaultExtent, &field);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_boolean(&field->properties["html"], 1);
    if (!fvm_text_catalog(field))
    {
        fvm_value_boolean(&field->properties[FVM_TEXT_FIELD_EMBED_MODE_KEY], false);
        field->attributes[FVM_TEXT_FIELD_EMBED_MODE_KEY] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
    mark_display(clip, NativeTextField);
    state->properties["static_art"] = number(1);
    state->properties["text_field"] = object(field);
    field->properties["_text_owner"] = object(clip);
    out = object(clip);
    return FVM_OK;
}


/* EN: Match an allowed field option using counted strings.
 * RU: Проверить допустимый параметр поля по строке с длиной. */
bool valid_option(const PropertyName &member, const FVM_Value &value)
{
    if (!std::strcmp(member.name, "autoSize"))
    {
        return core_name(value, "none") || core_name(value, "left") ||
            core_name(value, "center") || core_name(value, "right");
    }
    return std::strcmp(member.name, "type") != 0 || core_name(value, "dynamic") || core_name(value, "input");
}
}


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result construct_text(Script &script, GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script.context;
    if (id == NativeFont)
    {
        return construct_font(context, count, out);
    }
    if (count > (id == NativeTextField ? 0 : FormatArguments))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of text constructor arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id == NativeTextField)
    {
        return make_text_field(script, out);
    }
    FVM_Object *format = 0;
    FVM_Result result = fvm_standard_text_install(context);
    if (result == FVM_OK)
    {
        result = fvm_construct(context, "TextFormat", static_cast<unsigned int>(count), args, &format);
    }
    if (result == FVM_OK)
    {
        out = object(format);
    }
    return result;
}


/* EN/RU: See text_field.hpp. / См. text_field.hpp. */
bool has_text_property(FVM_Object *clip, const FVM_Value &name)
{
    return property(name) && fvm_movieclip_text_field(clip);
}


/* EN/RU: See text_field.hpp. / См. text_field.hpp. */
bool text_format_property(const FVM_Value &name)
{
    const char *const keys[] = {"font", "size", "color", "bold", "italic", "underline", "url", "target",
        "align", "leftMargin", "rightMargin", "indent", "leading", "blockIndent", "bullet", "kerning",
        "letterSpacing", "tabStops"};
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        if (core_name(name, keys[i]))
        {
            return true;
        }
    }
    return false;
}


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result read_text_property(FVM_Object &clip, const FVM_Value &name, FVM_Value &out)
{
    const PropertyName *member = property(name);
    FVM_Object *field = member ? fvm_movieclip_text_field(&clip) : 0;
    if (!field)
    {
        return FVM_NOT_FOUND;
    }
    if (member->native)
    {
        return fvm_object_get(clip.owner, field, member->native, &out);
    }
    if (core_name(name, "numLines"))
    {
        return fvm_textfield_line_query(*field, FVM_TEXT_LINE_COUNT, 0, out);
    }
    if (member->type == TextFormatType)
    {
        return fvm_object_call(clip.owner, field, "getNewTextFormat", 0, 0, &out);
    }
    if (member->type == BooleanType)
    {
        const fvm_movieclip_storage::Properties::const_iterator stored = field->properties.find(FVM_TEXT_KEEP_SELECTION);
        fvm_value_boolean(&out, stored != field->properties.end() && stored->second.type == FVM_VALUE_BOOLEAN &&
            stored->second.boolean);
        return FVM_OK;
    }
    size_t anchor = 0, caret = 0;
    const FVM_Result result = fvm_textfield_selection(clip.owner, field, anchor, caret);
    if (result == FVM_OK)
    {
        const size_t first = anchor < caret ? anchor : caret;
        const size_t last = anchor < caret ? caret : anchor;
        fvm_value_number(&out, core_name(name, "selectionBeginIndex") ? first :
            core_name(name, "selectionEndIndex") ? last : caret);
    }
    return result;
}


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result write_text_property(FVM_Object &clip, const FVM_Value &name, const FVM_Value &value)
{
    const PropertyName *member = property(name);
    FVM_Object *field = member ? fvm_movieclip_text_field(&clip) : 0;
    if (!field)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = clip.owner;
    if (member->type == VoidType)
    {
        return raise_error(context, NativeReferenceError, "Text property is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    FVM_Value converted = value;
    FVM_Result result = coerce(context, converted, member->type);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!valid_option(*member, converted))
    {
        return raise_error(context, NativeArgumentError, "Invalid TextField option", OptionError);
    }
    FVM_Value ignored;
    if (core_name(name, "htmlText"))
    {
        result = fvm_textfield_set_avm2_markup(*field, converted);
    }
    else if (member->native)
    {
        result = fvm_object_set(context, field, member->native, &converted);
    }
    else if (member->type == BooleanType)
    {
        field->properties[FVM_TEXT_KEEP_SELECTION] = converted;
    }
    else
    {
        result = converted.type == FVM_VALUE_NULL ?
            raise_error(context, NativeTypeError, "Missing TextFormat", NullArgument) :
            fvm_object_call(context, field, "setNewTextFormat", 1, &converted, &ignored);
    }
    return result == FVM_OK ? fvm_stage_request_update(context) : result;
}


/* EN/RU: See text_field.hpp. / См. text_field.hpp. */
bool text_option_class(GlobalNative id)
{
    return id == NativeTextFieldAutoSize || id == NativeTextFieldType ||
        id == NativeTextFormatAlign || id == NativeFontStyle || id == NativeFontType;
}


/* EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result text_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    static const TextConstant constants[] = {
        {NativeTextFieldAutoSize, "NONE", "none"},
        {NativeTextFieldAutoSize, "LEFT", "left"},
        {NativeTextFieldAutoSize, "CENTER", "center"},
        {NativeTextFieldAutoSize, "RIGHT", "right"},
        {NativeTextFieldType, "DYNAMIC", "dynamic"},
        {NativeTextFieldType, "INPUT", "input"},
        {NativeTextFormatAlign, "LEFT", "left"},
        {NativeTextFormatAlign, "CENTER", "center"},
        {NativeTextFormatAlign, "RIGHT", "right"},
        {NativeTextFormatAlign, "JUSTIFY", "justify"},
        {NativeFontStyle, "BOLD", "bold"},
        {NativeFontStyle, "BOLD_ITALIC", "boldItalic"},
        {NativeFontStyle, "ITALIC", "italic"},
        {NativeFontStyle, "REGULAR", "regular"},
        {NativeFontType, "DEVICE", "device"},
        {NativeFontType, "EMBEDDED", "embedded"}
    };
    for (size_t i = 0; i < sizeof(constants) / sizeof(*constants); ++i)
    {
        if (constants[i].owner == id && core_name(name, constants[i].name))
        {
            return fvm_value_string(&out, constants[i].value);
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See text_field.hpp. / См. text_field.hpp. */
size_t text_arity(FVM_Object *clip, const FVM_Value &name)
{
    if (clip && !fvm_movieclip_text_field(clip))
    {
        return FVM_AVM2_NO_METHOD;
    }
    if (core_name(name, "appendText") || core_name(name, "replaceSelectedText") ||
        core_name(name, "getLineMetrics") || text_line_method(name) != FVM_TEXT_LINE_COUNT)
    {
        return 1;
    }
    if (core_name(name, "replaceText") || core_name(name, "setTextFormat"))
    {
        return 3;
    }
    return core_name(name, "getTextFormat") || core_name(name, "setSelection") ||
        core_name(name, "getLineIndexAtPoint") ? 2 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result TextOperation::call(FVM_Object &clip, const FVM_Value &name, size_t count,
                               const FVM_Value *args, FVM_Value &out)
{
    FVM_Object *field = fvm_movieclip_text_field(&clip);
    const size_t arity = text_arity(&clip, name);
    if (!field || arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = clip.owner;
    const bool get_format = core_name(name, "getTextFormat");
    const bool set_format = core_name(name, "setTextFormat");
    if (count > arity || count < (get_format ? 0 : set_format ? 1 : arity))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of text arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    const bool append = core_name(name, "appendText");
    const bool replace_selected = core_name(name, "replaceSelectedText");
    const bool line_at = core_name(name, "getLineIndexAtPoint");
    const size_t prefix = append ? 2 : 0;
    for (size_t i = 0; i < count; ++i)
    {
        const Type type = line_at ? NumberType : set_format && i == 0 ? TextFormatType :
            (append || replace_selected || (!get_format && !set_format && i == 2)) ? StringType : IntType;
        values[prefix + i] = args[i];
        const FVM_Result result = frame_.coerce_operand(values[prefix + i], type, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (line_at)
    {
        return fvm_textfield_line_at(*field, values[0].number, values[1].number, out);
    }
    if (core_name(name, "getLineMetrics"))
    {
        double pixels[6];
        const FVM_Result result = fvm_textfield_line_metrics(*field, static_cast<long>(values[0].number), pixels);
        if (result != FVM_OK)
        {
            return result == FVM_NOT_FOUND ? raise_error(context, NativeRangeError, "Text line index is out of range",
                FVM_AVM2_TEXT_LINE_BOUNDS) : result;
        }
        FVM_Value fields[6];
        for (size_t i = 0; i < 6; ++i)
        {
            fvm_value_number(&fields[i], pixels[i]);
        }
        return construct_record(context, NativeTextLineMetrics, 6, fields, out);
    }
    const FVM_TextLineQuery line = text_line_method(name);
    if (line != FVM_TEXT_LINE_COUNT)
    {
        const FVM_Result queried = fvm_textfield_line_query(*field, line, static_cast<long>(values[0].number), out);
        return queried == FVM_NOT_FOUND ? raise_error(context, NativeRangeError, "Text line index is out of range",
            FVM_AVM2_TEXT_LINE_BOUNDS) : queried;
    }
    FVM_Result result = FVM_OK;
    if (replace_selected || core_name(name, "setSelection"))
    {
        FVM_Object *focused = 0;
        result = fvm_input_get_keyboard_focus(context, &focused);
        fvm_value_undefined(&out);
        if (result != FVM_OK)
        {
            return result;
        }
        if (replace_selected)
        {
            result = fvm_textfield_replace_selected(context, field, values[0], focused == &clip);
            return result == FVM_OK ? fvm_stage_request_update(context) : result;
        }
        return fvm_textfield_select(context, field, values[0].number, values[1].number, focused == &clip);
    }
    if (append)
    {
        result = fvm_object_get(context, field, "length", &values[0]);
        values[1] = values[0];
        count = 3;
    }
    if (get_format || set_format)
    {
        const size_t first = set_format ? 1 : 0;
        if (count > first && values[first].number == -1)
        {
            count = first;
        }
        else if (count == first + 2 && values[first + 1].number == -1)
        {
            result = fvm_object_get(context, field, "length", &values[first + 1]);
        }
        if (set_format)
        {
            if (values[0].type != FVM_VALUE_OBJECT)
            {
                return raise_error(context, NativeTypeError, "Missing TextFormat", NullArgument);
            }
            const FVM_Value style = values[0];
            for (size_t i = 1; i < count; ++i)
            {
                values[i - 1] = values[i];
            }
            values[count - 1] = style;
        }
    }
    if (result == FVM_OK)
    {
        const char *method = get_format ? "getTextFormat" : set_format ? "setTextFormat" : "replaceText";
        result = fvm_object_call(context, field, method, static_cast<unsigned int>(count), values.begin(), &out);
    }
    return result == FVM_OK && !get_format ? fvm_stage_request_update(context) : result;
}
}
