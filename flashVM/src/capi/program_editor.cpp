/* Copyright (c) 2026 bhgv
 * EN: Update a source TextField and its native syntax palette.
 * RU: Обновить поле исходника и его нативную палитру синтаксиса.
 */
#include "program_editor.hpp"
#include "program_syntax.h"
#include "../core/runtime.hpp"
#include "flashvm/execution.h"
#include "flashvm/utf8.h"
#include <new>
#include <string>

namespace
{
const size_t viewport_bytes = 16384; /* Up to 4096 four-byte scalars. */
const size_t prefix_bytes = 8U * 1024U * 1024U; /* Bounded full editor snapshot. */


/* EN: Admit one bounded integral coordinate from ActionScript.
 * RU: Принять ограниченную целую координату ActionScript. */
bool index(const FVM_Value &value, size_t limit, size_t &result)
{
    if (value.type != FVM_VALUE_NUMBER || !(value.number >= 0 && value.number <= limit))
    {
        return false;
    }
    result = (size_t)value.number;
    return result == value.number;
}


/* EN: Use Limbo syntax for the Limbo source selector.
 * RU: Использовать синтаксис Limbo для его селектора исходника. */
bool limbo(const FVM_Value &value)
{
    return fvm_value_string_size(&value) == 5 && std::memcmp(value.string, "limbo", 5) == 0;
}


/* EN: Find the first offset after the edited line, including its line terminator.
 * RU: Найти позицию после изменённой строки, включая её перевод строки. */
size_t next_line(const std::string &text, size_t from)
{
    const size_t newline = text.find('\n', from);
    return newline == std::string::npos ? text.size() : newline + 1;
}


/* EN: Compute a UTF-8 byte position from a UTF-16 TextField offset.
 * RU: Вычислить байтовую позицию UTF-8 по смещению TextField в UTF-16. */
bool byte_at(const std::string &text, size_t units, size_t &byte)
{
    byte = 0;
    while (units && byte < text.size())
    {
        unsigned long codepoint;
        if (fvm_utf8_read(text.data(), text.size(), &byte, &codepoint) != FVM_UTF8_OK)
        {
            return false;
        }
        const unsigned width = codepoint > 0xffffUL ? 2 : 1;
        if (units < width)
        {
            return false;
        }
        units -= width;
    }
    return units == 0;
}


/* [GC:] EN: Publish native colors via the TextField renderer's scalar palette.
 * RU: Передать нативные цвета в символьную палитру отрисовщика TextField. */
FVM_Result palette(FVM_Context *context, FVM_Object *field, const std::string &mask)
{
    static const unsigned inks[] = {2107702, 2563497, 9840911, 7742883, 3768645};
    FVM_Value entries[6], colors;
    FVM_Result result = fvm_value_string_bytes(entries, mask.data(), mask.size());
    if (result != FVM_OK)
    {
        return result;
    }
    for (unsigned i = 0; i < 5; ++i)
    {
        fvm_value_number(entries + 1 + i, inks[i]);
    }
    result = fvm_exec_literal_array(context, 6, entries, &colors);
    return result == FVM_OK ? fvm_object_set(context, field, "colorRuns", &colors) : result;
}


/* EN: Lex a range, appending one palette character per Unicode scalar.
 * RU: Разобрать диапазон, добавив один индекс палитры на символ Unicode. */
unsigned color_range(const std::string &text, size_t first, size_t end,
                     bool language, unsigned state, std::string &mask)
{
    const size_t start = mask.size();
    if (first == end)
    {
        return state;
    }
    mask.resize(start + end - first);
    state = fvm_program_lex(text.data() + first, end - first, language, state, &mask[start]);
    size_t count = start;
    for (size_t byte = first; byte < end; ++byte)
    {
        count += ((unsigned char)text[byte] & 0xc0U) != 0x80U;
    }
    mask.resize(count);
    return state;
}


/* EN: Preserve the previous palette before the changed line and after convergence.
 * RU: Сохранить прежнюю палитру до изменившейся строки и после совпадения состояния. */
std::string recolor(const std::string &old, const std::string &text, const std::string &previous,
                    size_t edit, size_t erased, size_t inserted, bool language, unsigned initial)
{
    size_t first = edit ? old.rfind('\n', edit - 1) : std::string::npos;
    first = first == std::string::npos ? 0 : first + 1;
    const size_t old_end = next_line(old, edit + erased);
    const size_t end = old_end - erased + inserted;
    size_t begin_index = 0, end_index = 0;
    fvm_utf8_validate(old.data(), first, &begin_index);
    fvm_utf8_validate(old.data(), old_end, &end_index);
    std::string mask(previous, 0, begin_index);
    const unsigned at_line = fvm_program_lex(old.data(), first, language, initial, 0);
    const unsigned after_edit = color_range(text, first, end, language, at_line, mask);
    if (after_edit == fvm_program_lex(old.data() + first, old_end - first, language, at_line, 0))
    {
        mask.append(previous, end_index, std::string::npos);
    }
    else
    {
        color_range(text, end, text.size(), language, after_edit, mask);
    }
    return mask;
}
}


/* EN: Return lexical state at the end of one copied source prefix.
 * RU: Вернуть состояние лексера в конце переданного префикса исходника. */
FVM_Result fvm_program_editor_state(FVM_Context *, FVM_Object *, unsigned count, const FVM_Value *args,
                                    FVM_Value *out, void *)
{
    size_t state;
    if (count != 3 || args[0].type != FVM_VALUE_STRING || args[1].type != FVM_VALUE_STRING ||
        !index(args[2], 255, state) || fvm_value_string_size(args) > prefix_bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_number(out, fvm_program_lex(args[0].string, fvm_value_string_size(args), limbo(args[1]),
        (unsigned)state, 0));
    return FVM_OK;
}


/* [GC:] EN: Display a new viewport or insert at one UTF-16 offset in the displayed field.
 * RU: Показать новый вид или вставить текст в показанное поле по смещению UTF-16. */
FVM_Result fvm_program_editor_show(FVM_Context *context, FVM_Object *, unsigned count, const FVM_Value *args,
                                   FVM_Value *out, void *)
{
    size_t state, position = 0, removed = 0;
    if ((count != 4 && count != 6) || args[0].type != FVM_VALUE_OBJECT || !args[0].object ||
        args[0].object->resource_kind != FVM_RESOURCE_TEXT_FIELD || args[1].type != FVM_VALUE_STRING ||
        args[2].type != FVM_VALUE_STRING || !index(args[3], 255, state) ||
        fvm_value_string_size(args + 1) > viewport_bytes ||
        (count == 6 && (!index(args[4], viewport_bytes, position) ||
         !index(args[5], viewport_bytes - position, removed))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *field = args[0].object;
    const bool language = limbo(args[2]);
    try
    {
        const std::string inserted(args[1].string, fvm_value_string_size(args + 1));
        std::string text(inserted), mask;
        FVM_Value old, colors, prior;
        FVM_Result status;
        if (count == 6)
        {
            size_t byte, last, scalars;
            if (fvm_object_get(context, field, "text", &old) != FVM_OK || old.type != FVM_VALUE_STRING ||
                fvm_value_string_size(&old) > viewport_bytes)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const std::string previous(old.string, fvm_value_string_size(&old));
            if (!byte_at(previous, position, byte) || !byte_at(previous, position + removed, last) ||
                previous.size() - (last - byte) > viewport_bytes - inserted.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            text = previous;
            text.replace(byte, last - byte, inserted);
            if (fvm_object_get(context, field, "colorRuns", &colors) == FVM_OK &&
                colors.type == FVM_VALUE_OBJECT && fvm_object_get(context, colors.object, "0", &prior) == FVM_OK &&
                prior.type == FVM_VALUE_STRING &&
                fvm_utf8_validate(previous.data(), previous.size(), &scalars) == FVM_UTF8_OK &&
                scalars == fvm_value_string_size(&prior))
            {
                mask = recolor(previous, text, std::string(prior.string, scalars), byte, last - byte, inserted.size(),
                    language, (unsigned)state);
            }
            FVM_Value splice[3], ignored;
            splice[0] = args[4];
            fvm_value_number(splice + 1, (double)(position + removed));
            splice[2] = args[1];
            status = fvm_object_call(context, field, "replaceText", 3, splice, &ignored);
        }
        else
        {
            status = fvm_object_set(context, field, "text", args + 1);
        }
        if (status == FVM_OK && mask.empty())
        {
            color_range(text, 0, text.size(), language, (unsigned)state, mask);
        }
        fvm_value_boolean(out, status == FVM_OK);
        return status == FVM_OK ? palette(context, field, mask) : status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
