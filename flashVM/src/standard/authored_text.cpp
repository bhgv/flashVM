/* Copyright (c) 2026 bhgv
 * EN: Bind authored device and embedded text to the native TextField layout and display paths.
 * RU: Подключение авторского текста к общим раскладке и отрисовке TextField.
 */
#include "authored_text.hpp"
#include "text_embedded_font.hpp"
#include "../core/native_call_guard.hpp"
#include "../swf/text_tags.h"
#include "flashvm/standard_text.h"
#include "flashvm/value.h"
#include <cstring>

namespace
{


/* EN: Borrow one validated scalar from the immutable, owner-local template.
 * RU: Взять значение из неизменяемого шаблона текущего контекста. */
const FVM_Value *property(const FVM_Object *record, const char *key, FVM_ValueType expected_type)
{
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator entry = record->properties.find(key);
    return entry != record->properties.end() && entry->second.type == expected_type ? &entry->second : 0;
}


/* [GC:] EN: Copy numeric text format fields into the new format and apply it
 * before populating the field. The default future format determines initial metrics.
 * RU: Скопировать числовые параметры в новый формат и применить его до
 * заполнения поля. Начальные метрики берутся из формата для вставок. */
FVM_Result format_field(FVM_Context *context, FVM_Object *record, FVM_Object *field)
{
    FVM_Object *format = 0;
    FVM_Result result = fvm_construct(context, "TextFormat", 0, 0, &format);
    if (result != FVM_OK)
    {
        return result;
    }
    const char *const keys[] = {"size", "color", "leftMargin", "rightMargin", "indent", "leading"};
    for (size_t index = 0; index < sizeof(keys) / sizeof(keys[0]); ++index)
    {
        const FVM_Value *value = property(record, keys[index], FVM_VALUE_NUMBER);
        if (!value)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = fvm_object_set(context, format, keys[index], value);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const FVM_Value *alignment = property(record, "alignment", FVM_VALUE_NUMBER);
    const char *const alignments[] = {"left", "right", "center", "justify"};
    if (!alignment || !(alignment->number >= 0 && alignment->number <= FVM_SWF_EDIT_LAYOUT_ALIGN_JUSTIFY))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value value, ignored;
    fvm_value_string(&value, alignments[(unsigned int)alignment->number]);
    result = fvm_object_set(context, format, "align", &value);
    if (result == FVM_OK)
    {
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = format;
        result = fvm_object_call(context, field, "setNewTextFormat", 1, &value, &ignored);
    }
    return result;
}
}


/* [GC:] EN/RU: See authored_text.hpp. / См. authored_text.hpp. */
FVM_Result fvm_movieclip_attach_authored_text(FVM_Context *context, FVM_Object *symbol, FVM_Object *clip_state)
{
    const FVM_Value *value = property(symbol, "edit_text", FVM_VALUE_OBJECT);
    if (!value || !value->object || value->object->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *record = value->object;
    const FVM_Value *width = property(record, "_width", FVM_VALUE_NUMBER);
    const FVM_Value *height = property(record, "_height", FVM_VALUE_NUMBER);
    const FVM_Value *font = property(record, "font", FVM_VALUE_STRING);
    const FVM_Value *contents = property(record, "text", FVM_VALUE_STRING);
    const FVM_Value *options = property(record, "flags", FVM_VALUE_NUMBER);
    if (!width || !height || !font || !contents || !options || !(options->number >= 0 && options->number <= 65535))
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* [GC:] Keep the unpublished field and format alive while native setters stage the layout. */
    FVM_NativeCallGuard guard(context);
    FVM_Result result = fvm_standard_text_install(context);
    if (result != FVM_OK)
    {
        return result;
    }
    const unsigned int flags = (unsigned int)options->number;
    FVM_Object *field = 0;
    if (flags & FVM_SWF_EDIT_USE_OUTLINES)
    {
        const FVM_Value *face = property(record, "outline_face", FVM_VALUE_OBJECT);
        if (!face)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = fvm_textfield_create_embedded(context, face->object, width->number, height->number, &field);
    }
    else
    {
        const char *family = !std::memchr(font->string, 0, fvm_value_string_size(font)) &&
            context->fonts.find(font->string) != context->fonts.end() ? font->string : 0;
        result = fvm_textfield_create(context, family, width->number, height->number, &field);
    }
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND ? FVM_UNSUPPORTED : result;
    }
    fvm_text_bind_catalog(field, clip_state, (flags & FVM_SWF_EDIT_USE_OUTLINES) != 0);
    const char *const positions[] = {"_x", "_y"};
    for (size_t index = 0; index < sizeof(positions) / sizeof(positions[0]); ++index)
    {
        const FVM_Value *point = property(record, positions[index], FVM_VALUE_NUMBER);
        if (!point)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = fvm_object_set(context, field, positions[index], point);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const char *const switches[] = {"multiline", "wordWrap", "border", "background", "html", "password"};
    const unsigned int bits[] = {FVM_SWF_EDIT_MULTILINE, FVM_SWF_EDIT_WORD_WRAP, FVM_SWF_EDIT_BORDER,
        FVM_SWF_EDIT_BORDER, FVM_SWF_EDIT_HTML, FVM_SWF_EDIT_PASSWORD};
    FVM_Value output;
    for (size_t index = 0; index < sizeof(bits) / sizeof(bits[0]); ++index)
    {
        fvm_value_boolean(&output, (flags & bits[index]) != 0);
        result = fvm_object_set(context, field, switches[index], &output);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_value_boolean(&output, (flags & FVM_SWF_EDIT_NO_SELECT) == 0);
    result = fvm_object_set(context, field, "selectable", &output);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_string(&output, (flags & FVM_SWF_EDIT_READ_ONLY) ? "dynamic" : "input");
    result = fvm_object_set(context, field, "type", &output);
    const FVM_Value *maximum = property(record, "maxChars", FVM_VALUE_NUMBER);
    const FVM_Value *opacity = property(record, "opacity", FVM_VALUE_NUMBER);
    const FVM_Value *variable = property(record, "variable", FVM_VALUE_STRING);
    if (!maximum || !opacity || !variable)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(context, field, "maxChars", maximum);
    }
    if (result == FVM_OK)
    {
        fvm_value_number(&output, opacity->number * 100 / 255);
        result = fvm_object_set(context, field, "_authorTextAlpha", &output);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(context, field, "variable", variable);
    }
    if (result == FVM_OK)
    {
        result = format_field(context, record, field);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(context, field, (flags & FVM_SWF_EDIT_HTML) ? "htmlText" : "text", contents);
    }
    if (result == FVM_OK && (flags & FVM_SWF_EDIT_AUTO_SIZE))
    {
        fvm_value_boolean(&output, 1);
        result = fvm_object_set(context, field, "autoSize", &output);
    }
    if (result == FVM_OK)
    {
        fvm_value_undefined(&output);
        output.type = FVM_VALUE_OBJECT;
        output.object = field;
        clip_state->properties["text_field"] = output;
        fvm_value_number(&output, 1);
        clip_state->properties["static_art"] = output;
        fvm_value_number(&output, 0);
        clip_state->properties["playing"] = output;
    }
    return result;
}
