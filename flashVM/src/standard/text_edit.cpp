/* Copyright (c) 2026 bhgv
 * EN: Apply committed UTF-8 input to the current native selection without splitting a scalar.
 * RU: Применение ввода UTF-8 к текущему выделению без разрыва символа Unicode.
 */
#include "text_edit.hpp"
#include "text_constants.h"
#include "text_input_policy.hpp"
#include "text_listeners.hpp"
#include "movieclip_storage.hpp"
#include "stage_update.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/optional_method.hpp"
#include "flashvm/clip_actions.h"
#include "flashvm/input.h"
#include "flashvm/keyboard.h"
#include "flashvm/utf8.h"
#include <cmath>
#include <cstring>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Copy UTF-16 boundaries indexed by actual Unicode scalars.
 * RU: Скопировать границы UTF-16 с индексами по символам Unicode. */
FVM_Result boundaries(FVM_Context *context, FVM_Object *field, fvm_detail::vector<size_t> &out)
{
    if (!field || field->owner != context || field->resource_kind != FVM_RESOURCE_TEXT_FIELD)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value text;
    const FVM_Result result = fvm_object_get(context, field, "text", &text);
    if (result != FVM_OK || text.type != FVM_VALUE_STRING)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    const size_t size = fvm_value_string_size(&text);
    size_t byte = 0;
    size_t unit = 0;
    out.push_back(0);
    while (byte < size)
    {
        unsigned long codepoint = 0;
        if (fvm_utf8_read(text.string, size, &byte, &codepoint) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        unit += codepoint > 0xffffUL ? 2 : 1;
        out.push_back(unit);
    }
    return FVM_OK;
}


/* EN: Choose the scalar boundary at or immediately before an AS index.
 * RU: Выбрать границу символа у позиции AS или перед ней. */
size_t scalar_at(const fvm_detail::vector<size_t> &positions, double units)
{
    if (!(units > 0))
    {
        return 0;
    }
    size_t first = 0;
    size_t last = positions.size();
    while (last - first > 1)
    {
        const size_t middle = first + (last - first) / 2;
        if (positions[middle] <= units)
        {
            first = middle;
        }
        else
        {
            last = middle;
        }
    }
    return first;
}


/* EN: A stored position may need clamping after an independent script edit.
 * RU: Ограничить сохранённую позицию после внешнего изменения текста. */
size_t stored(FVM_Object *field, const char *key, const fvm_detail::vector<size_t> &positions)
{
    const Properties::const_iterator value = field->properties.find(key);
    return value != field->properties.end() && value->second.type == FVM_VALUE_NUMBER ?
        scalar_at(positions, value->second.number) : 0;
}


/* [GC:] EN: Draw borrowed scalar endpoints, or hide the preview for negative indices.
 * RU: Показать выделение по переданным индексам символов либо скрыть его при отрицательных индексах. */
FVM_Result preview(FVM_Context *context, FVM_Object *field, double anchor, double caret)
{
    const FVM_Value args[] = {number(anchor), number(caret), number(FVM_TEXT_INPUT_SELECTION_RGB), number(FVM_TEXT_INPUT_CARET_RGB)};
    FVM_Value ignored;
    const FVM_Result result = fvm_object_call(context, field, "setSelectionPreview", 4, args, &ignored);
    if (result == FVM_OK)
    {
        context->stage_update_pending = true;
    }
    return result;
}


/* [GC:] EN: Publish the logical endpoints and, for a focused field, its scalar preview.
 * RU: Опубликовать границы выделения и показать их в поле с фокусом. */
FVM_Result select(FVM_Context *context, FVM_Object *field, const fvm_detail::vector<size_t> &positions,
    size_t anchor, size_t caret, bool show = true)
{
    const FVM_Result result = show ? preview(context, field, anchor, caret) : FVM_OK;
    if (result == FVM_OK)
    {
        field->properties["_selection_anchor"] = number(positions[anchor]);
        field->properties["_selection_caret"] = number(positions[caret]);
    }
    return result;
}


/* [GC:] EN: Resolve the focused wrapper to its attached input field.
 * RU: Получить редактируемое поле за обёрткой в фокусе. */
FVM_Result focused(FVM_Context *context, FVM_Object *&field)
{
    FVM_Object *clip = 0;
    const FVM_Result result = fvm_input_get_keyboard_focus(context, &clip);
    field = result == FVM_OK ? fvm_movieclip_text_field(clip) : 0;
    if (!fvm_textfield_is_input(field))
    {
        field = 0;
    }
    return result;
}


/* [GC:] EN: Snapshot onChanged recipients before calling field or listener scripts.
 * RU: Снять список получателей onChanged до выполнения сценариев. */
FVM_Result changed(FVM_Context *context, FVM_Object *field)
{
    FVM_Object *listeners = 0;
    FVM_Result result = fvm_textfield_listener_registry(context, field, &listeners);
    if (result != FVM_OK && result != FVM_NOT_FOUND)
    {
        return result;
    }
    fvm_detail::vector<FVM_Object *> snapshot;
    if (result == FVM_OK)
    {
        for (Slots::const_iterator i = listeners->indexed.begin(); i != listeners->indexed.end(); ++i)
        {
            snapshot.push_back(i->second.object);
        }
    }
    FVM_StageUpdateEventScope stage(context, true);
    result = fvm_object_call_optional(context, field, "onChanged");
    FVM_Value receiver = object(field);
    for (size_t i = 0; result == FVM_OK && i < snapshot.size(); ++i)
    {
        result = fvm_object_call_optional_args(context, snapshot[i], "onChanged", 1, &receiver);
    }
    return result;
}


/* [GC:] EN: Replace one UTF-16 interval and move the caret after the inserted scalars.
 * RU: Заменить диапазон UTF-16 и поставить курсор после вставленных символов. */
FVM_Result replace(FVM_Context *context, FVM_Object *field, size_t first, size_t last,
    const FVM_Value &text, bool notify)
{
    size_t count = 0;
    size_t offset = 0;
    const size_t size = fvm_value_string_size(&text);
    while (offset < size)
    {
        unsigned long codepoint = 0;
        if (fvm_utf8_read(text.string, size, &offset, &codepoint) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        count += codepoint > 0xffffUL ? 2 : 1;
    }
    if (first == last && !count)
    {
        return FVM_OK;
    }
    FVM_Value args[] = {number(first), number(last), text};
    FVM_Value ignored;
    FVM_Result result = fvm_object_call(context, field, "replaceText", 3, args, &ignored);
    if (result == FVM_OK)
    {
        const size_t next = first + count;
        result = fvm_textfield_select(context, field, next, next);
    }
    return result == FVM_OK && notify ? changed(context, field) : result;
}


/* [GC:] EN: Accept only whole printable scalars and authored line breaks within maxChars.
 * RU: Вставить целые печатные символы и допустимые переводы строк до maxChars. */
FVM_Result insert(FVM_Context *context, FVM_Object *field, const char *bytes, size_t size)
{
    fvm_detail::vector<size_t> positions;
    FVM_Result result = boundaries(context, field, positions);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t anchor = stored(field, "_selection_anchor", positions);
    const size_t caret = stored(field, "_selection_caret", positions);
    const size_t first = positions[anchor < caret ? anchor : caret];
    const size_t last = positions[anchor < caret ? caret : anchor];
    size_t cap = FVM_TEXT_FIELD_MAX_UNITS;
    FVM_Value option;
    result = fvm_object_get(context, field, "maxChars", &option);
    if (result != FVM_OK)
    {
        return result;
    }
    if (option.type == FVM_VALUE_NUMBER && option.number > 0 && option.number < cap)
    {
        cap = (size_t)option.number;
    }
    const size_t unchanged = positions.back() - (last - first);
    size_t room = cap > unchanged ? cap - unchanged : 0;
    result = fvm_object_get(context, field, "multiline", &option);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool multiline = option.type == FVM_VALUE_BOOLEAN && option.boolean;
    result = fvm_object_get(context, field, "restrict", &option);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ExecutionWorkScope work(context);
    FVM_TextInputRestriction restriction;
    result = restriction.read(option, work);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_detail::vector<char> accepted;
    size_t offset = 0;
    while (offset < size)
    {
        const size_t begin = offset;
        unsigned long codepoint = 0;
        if (fvm_utf8_read(bytes, size, &offset, &codepoint) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (codepoint < 32 && !(multiline && (codepoint == 10 || codepoint == 13)))
        {
            continue;
        }
        bool allowed = false;
        result = restriction.allows(codepoint, work, allowed);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!allowed)
        {
            continue;
        }
        const size_t units = codepoint > 0xffffUL ? 2 : 1;
        if (units > room)
        {
            break;
        }
        room -= units;
        if (codepoint == 13)
        {
            if (offset < size && bytes[offset] == '\n')
            {
                ++offset;
            }
            accepted.push_back('\n');
        }
        else
        {
            for (size_t byte = begin; byte < offset; ++byte)
            {
                accepted.push_back(bytes[byte]);
            }
        }
    }
    if (accepted.empty())
    {
        return FVM_OK;
    }
    FVM_Value value;
    result = fvm_value_string_bytes(&value, accepted.begin(), accepted.size());
    return result == FVM_OK ? replace(context, field, first, last, value, true) : result;
}
}


/* [GC:] EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
FVM_Object *fvm_movieclip_text_field(FVM_Object *clip)
{
    FVM_Object *data = 0;
    FVM_Object *field = 0;
    return state(clip, data) == FVM_OK && private_object(data, "text_field", field) == FVM_OK &&
        field && field->resource_kind == FVM_RESOURCE_TEXT_FIELD ? field : 0;
}


/* EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
bool fvm_textfield_is_input(const FVM_Object *field)
{
    if (!field || field->resource_kind != FVM_RESOURCE_TEXT_FIELD)
    {
        return false;
    }
    const Properties::const_iterator type = field->properties.find("type");
    return type != field->properties.end() && type->second.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&type->second) == 5 && !std::memcmp(type->second.string, "input", 5);
}


/* [GC:] EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
FVM_Result fvm_textfield_select(FVM_Context *context, FVM_Object *field, double anchor, double caret, bool show)
{
    fvm_detail::vector<size_t> positions;
    const FVM_Result result = boundaries(context, field, positions);
    return result == FVM_OK ?
        select(context, field, positions, scalar_at(positions, anchor), scalar_at(positions, caret), show) : result;
}


/* [GC:] EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
FVM_Result fvm_textfield_focus_preview(FVM_Context *context, FVM_Object *previous, FVM_Object *next)
{
    const FVM_Result hidden = previous ? preview(context, previous, -1, -1) : FVM_OK;
    if (hidden != FVM_OK || !next || next->properties.find("_selection_anchor") == next->properties.end())
    {
        return hidden;
    }
    fvm_detail::vector<size_t> positions;
    const FVM_Result result = boundaries(context, next, positions);
    return result == FVM_OK ?
        preview(context, next, stored(next, "_selection_anchor", positions),
            stored(next, "_selection_caret", positions)) : result;
}


/* [GC:] EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
FVM_Result fvm_textfield_select_scalar(FVM_Context *context, FVM_Object *field, size_t scalar, bool extend)
{
    fvm_detail::vector<size_t> positions;
    const FVM_Result result = boundaries(context, field, positions);
    if (result != FVM_OK)
    {
        return result;
    }
    if (scalar >= positions.size())
    {
        scalar = positions.size() - 1;
    }
    return select(context, field, positions, extend ? stored(field, "_selection_anchor", positions) : scalar, scalar);
}


/* EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
FVM_Result fvm_textfield_selection(FVM_Context *context, FVM_Object *field, size_t &anchor, size_t &caret)
{
    fvm_detail::vector<size_t> positions;
    const FVM_Result result = boundaries(context, field, positions);
    if (result == FVM_OK)
    {
        anchor = positions[stored(field, "_selection_anchor", positions)];
        caret = positions[stored(field, "_selection_caret", positions)];
    }
    return result;
}


/* [GC:] EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
FVM_Result fvm_textfield_replace_selection(FVM_Context *context, FVM_Object *field, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *)
{
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t anchor = 0, caret = 0;
    const FVM_Result result = fvm_textfield_selection(context, field, anchor, caret);
    fvm_value_undefined(out);
    return result == FVM_OK ?
        replace(context, field, anchor < caret ? anchor : caret, anchor < caret ? caret : anchor, args[0], false) : result;
}


/* [GC:] EN/RU: See text_edit.hpp. / См. text_edit.hpp. */
FVM_Result fvm_textfield_input_key(FVM_Context *context, unsigned key)
{
    FVM_Object *field = 0;
    FVM_Result result = focused(context, field);
    if (result != FVM_OK || !field)
    {
        return result;
    }
    const bool all = context->keyboard.down[FVM_KEY_CONTROL] && (key == 'a' || key == 'A');
    if (!all && !(key == FVM_CLIP_KEY_LEFT || key == FVM_CLIP_KEY_RIGHT || key == FVM_CLIP_KEY_HOME ||
        key == FVM_CLIP_KEY_END || key == FVM_CLIP_KEY_DELETE || key == FVM_CLIP_KEY_BACKSPACE ||
        key == FVM_CLIP_KEY_ENTER))
    {
        return FVM_OK;
    }
    if (key == FVM_CLIP_KEY_ENTER)
    {
        return insert(context, field, "\n", 1);
    }
    fvm_detail::vector<size_t> positions;
    result = boundaries(context, field, positions);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t end = positions.size() - 1;
    const size_t anchor = stored(field, "_selection_anchor", positions);
    const size_t caret = stored(field, "_selection_caret", positions);
    const size_t first = anchor < caret ? anchor : caret;
    const size_t last = anchor < caret ? caret : anchor;
    if (all)
    {
        return select(context, field, positions, 0, end);
    }
    if (key == FVM_CLIP_KEY_BACKSPACE || key == FVM_CLIP_KEY_DELETE)
    {
        FVM_Value empty;
        fvm_value_string(&empty, "");
        const size_t begin = first != last || key == FVM_CLIP_KEY_DELETE || !first ? first : first - 1;
        const size_t finish = first != last || key == FVM_CLIP_KEY_BACKSPACE || last == end ? last : last + 1;
        return replace(context, field, positions[begin], positions[finish], empty, true);
    }
    const bool extend = context->keyboard.down[FVM_KEY_SHIFT] != 0;
    size_t next = key == FVM_CLIP_KEY_END ? end : 0;
    if (key == FVM_CLIP_KEY_LEFT)
    {
        next = !extend && first != last ? first : caret ? caret - 1 : 0;
    }
    else if (key == FVM_CLIP_KEY_RIGHT)
    {
        next = !extend && first != last ? last : caret < end ? caret + 1 : end;
    }
    return select(context, field, positions, extend ? anchor : next, next);
}


/* [GC:] EN/RU: See flashvm/input.h. / См. flashvm/input.h. */
extern "C" FVM_Result fvm_input_accepts_text(FVM_Context *context, int *enabled)
{
    if (!context || !enabled)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Object *field = 0;
        const FVM_Result result = focused(context, field);
        if (result == FVM_OK)
        {
            *enabled = field != 0;
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/input.h. / См. flashvm/input.h. */
extern "C" FVM_Result fvm_input_dispatch_text(FVM_Context *context, const char *bytes, size_t size)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        context->clip_input_dispatching || (!bytes && size) || size > FVM_TEXT_FIELD_MAX_BYTES ||
        (size && fvm_utf8_validate(bytes, size, 0) != FVM_UTF8_OK))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Object *field = 0;
        const FVM_Result result = focused(context, field);
        return result == FVM_OK && field && size ? insert(context, field, bytes, size) : result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
