/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read plain text from the current UTF-16 selection of a native TextField.
 * RU: Читать простой текст из текущего выделения UTF-16 нативного TextField.
 */
#include "text_edit.hpp"
#include "flashvm/standard.h"
#include "flashvm/utf8.h"


/* [GC:] EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
FVM_Result fvm_textfield_selected_text(FVM_Object &field, FVM_Value &out)
{
    FVM_Context *context = field.owner;
    size_t anchor = 0, caret = 0;
    FVM_Result result = fvm_textfield_selection(context, &field, anchor, caret);
    if (result != FVM_OK)
    {
        return result;
    }
    if (anchor == caret)
    {
        return fvm_value_string(&out, "");
    }
    FVM_Value contents;
    result = fvm_object_get(context, &field, "text", &contents);
    if (result != FVM_OK || contents.type != FVM_VALUE_STRING)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    const size_t first = anchor < caret ? anchor : caret;
    const size_t last = anchor < caret ? caret : anchor;
    const size_t size = fvm_value_string_size(&contents);
    size_t begin = 0, end = 0;
    for (size_t position = 0; position < last;)
    {
        if (position == first)
        {
            begin = end;
        }
        unsigned long codepoint = 0;
        if (fvm_utf8_read(contents.string, size, &end, &codepoint) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        position += codepoint > 0xffffUL ? 2 : 1;
    }
    FVM_Value slice;
    result = fvm_value_string_bytes(&slice, contents.string + begin, end - begin);
    return result == FVM_OK ? fvm_value_to_string(context, &slice, &out) : result;
}
