/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose counted text, styles and display layout through the native text field.
 * RU: Предоставить текст с длиной, стили и раскладку через нативное текстовое поле.
 */
#include "text_field.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "font.hpp"
#include "domain_resource.hpp"
#include "../swf/format_constants.h"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "slot_records.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/numeric_constants.h"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_construction.hpp"
#include "../standard/base_state.hpp"
#include "../standard/array_generic.hpp"
#include "../standard/text_edit.hpp"
#include "../standard/text_display.hpp"
#include "../standard/text_embedded_font.hpp"
#include "../standard/text_constants.h"
#include "../standard/text_html.hpp"
#include "../standard/xml/xml_internal.hpp"
#include "flashvm/property.h"
#include "flashvm/keyboard.h"
#include "flashvm/stage.h"
#include "flashvm/standard.h"
#include "flashvm/standard_text.h"
#include "flashvm/utf8.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const double DefaultExtent = 100; /* Initial TextField width and height in pixels. */
const unsigned int OptionError = 2008; /* Invalid member of a public enumeration. */
const unsigned int NullArgument = 2007; /* Required operand is null. */
const char WheelKey[] = "_text_wheel_enabled"; /* Missing on older fields and equivalent to true. */


#include "text_field_options.inc"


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
    {"alwaysShowSelection", 0, BooleanType}, {"mouseWheelEnabled", 0, BooleanType},
    {"selectedText", 0, VoidType}, {"styleSheet", 0, StyleSheetType}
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
FVM_Result construct_text(Script &script, GlobalNative id, size_t count, FVM_Value &out)
{
    FVM_Context *context = script.context;
    if (id == NativeFont)
    {
        return construct_font(context, count, out);
    }
    if (count)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of text constructor arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    return make_text_field(script, out);
}


/* EN/RU: See text_field.hpp. / См. text_field.hpp. */
bool has_text_property(FVM_Object *clip, const FVM_Value &name)
{
    return (property(name) || field_option(name)) && fvm_movieclip_text_field(clip);
}


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result read_text_property(FVM_Object &clip, const FVM_Value &name, FVM_Value &out)
{
    if (const FieldOption *option = field_option(name))
    {
        FVM_Object *field = fvm_movieclip_text_field(&clip);
        return field ? read_field_option(*field, *option, out) : FVM_NOT_FOUND;
    }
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
    if (member->type == StyleSheetType)
    {
        FVM_Object *sheet = 0;
        private_object(field, FVM_TEXT_HTML_STYLESHEET, sheet);
        out = object(sheet);
        return FVM_OK;
    }
    if (core_name(name, "numLines"))
    {
        return fvm_textfield_line_query(*field, FVM_TEXT_LINE_COUNT, 0, out);
    }
    if (core_name(name, "selectedText"))
    {
        return fvm_textfield_selected_text(*field, out);
    }
    if (member->type == TextFormatType)
    {
        return fvm_object_call(clip.owner, field, "getNewTextFormat", 0, 0, &out);
    }
    if (member->type == BooleanType)
    {
        const bool wheel = core_name(name, "mouseWheelEnabled");
        const Properties::const_iterator stored = field->properties.find(wheel ? WheelKey : FVM_TEXT_KEEP_SELECTION);
        fvm_value_boolean(&out, stored == field->properties.end() ? wheel :
            stored->second.type == FVM_VALUE_BOOLEAN && stored->second.boolean);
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
    if (const FieldOption *option = field_option(name))
    {
        FVM_Object *field = fvm_movieclip_text_field(&clip);
        return field ? write_field_option(*field, *option, value) : FVM_NOT_FOUND;
    }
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
    if (member->type == StyleSheetType)
    {
        field->properties[FVM_TEXT_HTML_STYLESHEET] = converted;
        return FVM_OK;
    }
    if (core_name(name, "htmlText"))
    {
        result = fvm_textfield_set_avm2_markup(*field, converted);
    }
    else if (member->native)
    {
        result = fvm_object_set(context, field, member->native, &converted);
    }
    else if (core_name(name, "mouseWheelEnabled"))
    {
        field->properties[WheelKey] = converted;
        return FVM_OK;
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


/* [GC:] EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result scroll_text_wheel(FVM_Object &clip, double delta)
{
    FVM_Object *field = fvm_movieclip_text_field(&clip);
    if (!field || delta == 0)
    {
        return FVM_OK;
    }
    const Properties::const_iterator wheel = field->properties.find(WheelKey);
    if (wheel != field->properties.end() && !wheel->second.boolean)
    {
        return FVM_OK;
    }
    FVM_TextFieldScrollInfo info;
    info.struct_size = sizeof(info);
    const FVM_Result result = fvm_textfield_scroll_info(clip.owner, field, &info);
    if (result != FVM_OK || info.maxscroll <= 1)
    {
        return result == FVM_UNSUPPORTED ? FVM_OK : result;
    }
    const FVM_Value offset = number(info.scroll - delta);
    return fvm_object_set(clip.owner, field, "scroll", &offset);
}


/* EN/RU: See text_field.hpp. / См. text_field.hpp. */
bool text_option_class(GlobalNative id)
{
    return id == NativeTextFieldAutoSize || id == NativeTextFieldType ||
        id == NativeTextFormatAlign || id == NativeFontStyle || id == NativeFontType;
}


/* EN/RU: See text_field.hpp. / См. text_field.hpp. */
FVM_Result text_constant(FVM_Context *context, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeFontType && core_name(name, "EMBEDDED_CFF"))
    {
        const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
        return movie && movie->swf_version >= FVM_SWF_VERSION_10 ?
            fvm_value_string(&out, "embeddedCFF") : FVM_NOT_FOUND;
    }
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
    if (core_name(name, "getRawText"))
    {
        return 0;
    }
    if (core_name(name, "appendText") || core_name(name, "replaceSelectedText") || core_name(name, "getImageReference") ||
        core_name(name, "getLineMetrics") || core_name(name, "getCharBoundaries") || text_line_method(name) != FVM_TEXT_LINE_COUNT)
    {
        return 1;
    }
    if (core_name(name, "replaceText") || core_name(name, "setTextFormat") || core_name(name, "insertXMLText"))
    {
        return 3;
    }
    return core_name(name, "getTextFormat") || core_name(name, "getTextRuns") || core_name(name, "getXMLText") ||
        core_name(name, "setSelection") ||
        core_name(name, "getLineIndexAtPoint") || core_name(name, "getCharIndexAtPoint") ? 2 : FVM_AVM2_NO_METHOD;
}


#include "text_runs.inc"
#include "text_rich_xml.inc"
#include "text_rich_xml_import.inc"
#include "text_calls.inc"
}
