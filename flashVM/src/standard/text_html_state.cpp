/* Copyright (c) 2026 bhgv
 * EN: Keep portable HTML spans and rebuild markup after text editing.
 * RU: Хранение переносимых участков HTML и восстановление разметки после правок.
 */
#include "text_html.hpp"
#include "text_constants.h"
#include "movieclip_storage.hpp"
#include "movieclip_state.hpp"
#include "../avm2/loader_state.hpp"
#include "../capi/text_layout_internal.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/execution.h"
#include "flashvm/standard_text.h"
#include "flashvm/utf8.h"
#include <cstdio>
#include <cstring>

namespace
{
using namespace fvm_movieclip_storage;
#include "text_html_image_state.inc"


/* EN: Add [first,last) with the supplied paint style to runs, coalescing neighbors.
 * RU: Добавить [first,last) с указанным оформлением в runs, объединяя соседей. */
void range(fvm_detail::vector<FVM_TextHTMLRun> &runs, size_t first, size_t last, const FVM_TextHTMLRun &style)
{
    if (first == last)
    {
        return;
    }
    if (!runs.empty() && runs.back().last == first && runs.back().rgb == style.rgb &&
        runs.back().underline == style.underline && fvm_text_html_same_font(runs.back(), style))
    {
        runs.back().last = last;
    }
    else
    {
        const FVM_TextHTMLRun value = {first, last, style.rgb, style.underline, style.size, style.face, style.variant};
        runs.push_back(value);
    }
}


/* [GC:] EN: Copy ranges into a managed graph ready for publication.
 * RU: Скопировать диапазоны в управляемый граф перед публикацией. */
FVM_Result store(FVM_Context *context, const fvm_detail::vector<FVM_TextHTMLRun> &runs, FVM_Object *&state)
{
    if (runs.size() > FVM_TEXT_PATH_RANGE_LIMIT)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result result = fvm_object_create(context, &state);
    for (size_t i = 0; result == FVM_OK && i < runs.size(); ++i)
    {
        FVM_Object *entry = 0;
        result = fvm_object_create(context, &entry);
        if (result == FVM_OK)
        {
            entry->properties["first"] = number(runs[i].first);
            entry->properties["last"] = number(runs[i].last);
            entry->properties["rgb"] = number(runs[i].rgb);
            if (runs[i].size)
            {
                entry->properties["size"] = number(runs[i].size);
            }
            if (runs[i].variant)
            {
                entry->properties["variant"] = number(runs[i].variant);
            }
            if (!runs[i].face.empty())
            {
                FVM_Value face;
                result = fvm_text_owned_bytes(context, runs[i].face.c_str(), runs[i].face.size(), face);
                if (result != FVM_OK)
                {
                    return result;
                }
                entry->properties["face"] = face;
            }
            if (runs[i].size || runs[i].variant || !runs[i].face.empty())
            {
                state->properties[FVM_TEXT_HTML_SIZED] = number(1);
            }
            if (runs[i].underline != FVM_TEXT_UNDERLINE_INHERIT)
            {
                FVM_Value enabled;
                fvm_value_boolean(&enabled, runs[i].underline == FVM_TEXT_UNDERLINE_ON);
                entry->properties["underline"] = enabled;
            }
            state->indexed[(unsigned long)i] = object(entry);
        }
    }
    return result;
}


/* EN: Copy a literal into the growing UTF-8 output.
 * RU: Скопировать литерал в растущий вывод UTF-8. */
void literal(fvm_detail::vector<char> &out, const char *escape)
{
    while (*escape)
    {
        out.push_back(*escape++);
    }
}


/* EN: Escape UTF-8 bytes in character data or a double-quoted attribute.
 * RU: Экранировать байты UTF-8 в тексте или атрибуте с двойными кавычками. */
void escape(fvm_detail::vector<char> &out, const char *text, size_t first, size_t last, bool attribute = false)
{
    for (size_t i = first; i < last; ++i)
    {
        switch (text[i])
        {
        case '&': literal(out, "&amp;"); break;
        case '<': literal(out, "&lt;"); break;
        case '>': literal(out, "&gt;"); break;
        case '"':
            if (attribute)
            {
                literal(out, "&quot;");
            }
            else
            {
                out.push_back(text[i]);
            }
            break;
        case '\n': literal(out, attribute ? "&#10;" : "<br>"); break;
        case '\0': literal(out, "&#0;"); break;
        default: out.push_back(text[i]); break;
        }
    }
}
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_owned_bytes(FVM_Context *context, const char *bytes, size_t size, FVM_Value &out)
{
    char *owned = new char[size + 1];
    if (size)
    {
        std::memcpy(owned, bytes, size);
    }
    owned[size] = 0;
    try
    {
        fvm_context_adopt_string(context, owned, size);
    }
    catch (...)
    {
        delete[] owned;
        throw;
    }
    return fvm_value_string_bytes(&out, owned, size);
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
bool fvm_text_html_condense(const FVM_Object *field)
{
    const Properties::const_iterator flag = field->properties.find(FVM_TEXT_HTML_CONDENSE);
    return flag != field->properties.end() && flag->second.type == FVM_VALUE_BOOLEAN && flag->second.boolean;
}


#include "text_html_image_layout.inc"


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_mode(FVM_Context *context, const FVM_Object *field, FVM_TextHTMLMode &mode)
{
    mode = FVM_TEXT_HTML_MARKUP;
    if (context->swf_loaded)
    {
        const Properties::const_iterator flag = field->properties.find("html");
        FVM_Value enabled;
        if (flag == field->properties.end())
        {
            mode = FVM_TEXT_HTML_PLAIN;
            return FVM_OK;
        }
        const FVM_Result result = fvm_exec_to_boolean(context, &flag->second, &enabled);
        if (result != FVM_OK || !enabled.boolean)
        {
            mode = FVM_TEXT_HTML_PLAIN;
            return result;
        }
    }
    if (fvm_text_html_condense(field))
    {
        mode = fvm_text_html_version(context) < FVM_TEXT_HTML_TRIM_LEADING_MIN_VERSION ?
            FVM_TEXT_HTML_CONDENSE_SPANS : FVM_TEXT_HTML_CONDENSE_LINES;
    }
    return FVM_OK;
}


/* EN: Prefer the active movie if scripts are running in a separately loaded clip.
 * RU: Использовать версию активного фильма при выполнении кода отдельно загруженного клипа. */
unsigned int fvm_text_html_version(FVM_Context *context)
{
    unsigned int local = 0;
    if (context->avm1_base_clip && fvm_movieclip_movie_version(context, context->avm1_base_clip, &local) == FVM_OK && local)
    {
        return local;
    }
    return context->swf_loaded ? context->swf_info.version : FVM_TEXT_HTML_TRIM_LEADING_MIN_VERSION;
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_prepare(FVM_Context *context, const FVM_Value &source, FVM_Value &plain, FVM_Object *&state,
    bool &kerning, FVM_TextHTMLMode mode, unsigned long base_size, FVM_TextHTMLBreaks breaks, const FVM_Object *sheet)
{
    if (source.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<char> bytes;
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    fvm_detail::vector<FVM_TextHTMLImage> images;
    FVM_Result result = fvm_text_html_parse(source.string, fvm_value_string_size(&source), bytes, runs, kerning, mode,
        base_size, breaks, sheet, breaks == FVM_TEXT_HTML_LEGACY_BREAKS ? 0 : &images);
    if (result == FVM_OK)
    {
        result = store(context, runs, state);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, state);
    result = store_images(*state, images);
    if (result == FVM_OK && mode == FVM_TEXT_HTML_MARKUP)
    {
        FVM_Value raw;
        result = fvm_text_owned_bytes(context, source.string, fvm_value_string_size(&source), raw);
        if (result == FVM_OK)
        {
            state->properties["source"] = raw;
        }
    }
    return result == FVM_OK ? fvm_text_owned_bytes(context, bytes.begin(), bytes.size(), plain) : result;
}


/* [GC:] EN: Read validated spans from a prepared managed HTML record.
 * RU: Прочитать проверенные диапазоны из подготовленной управляемой записи HTML. */
static FVM_Result read_runs(FVM_Context *context, FVM_Object *state, size_t bytes,
    fvm_detail::vector<FVM_TextHTMLRun> &runs)
{
    if (state->owner != context || state->indexed.size() > FVM_TEXT_PATH_RANGE_LIMIT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long previous = 0;
    for (unsigned long i = 0; i < state->indexed.size(); ++i)
    {
        const Slots::const_iterator value = state->indexed.find(i);
        FVM_Object *entry = value != state->indexed.end() && value->second.type == FVM_VALUE_OBJECT ?
            value->second.object : 0;
        unsigned long first, last, rgb;
        if (!entry || entry->owner != context || integer_field(entry, "first", (unsigned long)bytes, first) != FVM_OK ||
            integer_field(entry, "last", (unsigned long)bytes, last) != FVM_OK ||
            integer_field(entry, "rgb", FVM_TEXT_HTML_DEFAULT_RGB, rgb) != FVM_OK ||
            first != previous || first >= last)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Properties::const_iterator style = entry->properties.find("underline");
        if (style != entry->properties.end() && style->second.type != FVM_VALUE_BOOLEAN)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_TextRangeUnderline underline = style == entry->properties.end() ? FVM_TEXT_UNDERLINE_INHERIT :
            style->second.boolean ? FVM_TEXT_UNDERLINE_ON : FVM_TEXT_UNDERLINE_OFF;
        unsigned long size = 0;
        if (entry->properties.find("size") != entry->properties.end() &&
            (integer_field(entry, "size", FVM_TEXT_HTML_MAX_SIZE, size) != FVM_OK || !size))
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned long variant = 0;
        if (entry->properties.find("variant") != entry->properties.end() &&
            integer_field(entry, "variant", FVM_TEXT_FONT_VARIANTS, variant) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_TextHTMLRun part = {first, last, rgb, underline, size, fvm_detail::string(), (unsigned int)variant};
        const Properties::const_iterator face = entry->properties.find("face");
        if (face != entry->properties.end())
        {
            const FVM_Value &text = face->second;
            if (text.type != FVM_VALUE_STRING || !text.string || fvm_string_size(text) > FVM_TEXT_FONT_MAX_NAME ||
                std::memchr(text.string, 0, fvm_string_size(text)) ||
                fvm_utf8_validate(text.string, fvm_string_size(text), 0) != FVM_UTF8_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            part.face = fvm_detail::string(text.string, fvm_string_size(text));
        }
        range(runs, first, last, part);
        previous = last;
    }
    return previous == bytes ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_runs(FVM_Object *field, size_t bytes, fvm_detail::vector<FVM_TextHTMLRun> &runs)
{
    FVM_Object *state = 0;
    return private_object(field, FVM_TEXT_HTML_STATE, state) == FVM_OK && state ?
        read_runs(field->owner, state, bytes, runs) : FVM_OK;
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_sized_runs(FVM_Context *context, FVM_Object *state, size_t bytes,
    fvm_detail::vector<FVM_TextHTMLRun> &runs)
{
    return state && state->properties.find(FVM_TEXT_HTML_SIZED) != state->properties.end() ?
        read_runs(context, state, bytes, runs) : FVM_OK;
}


#include "text_html_format.inc"


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_range_paint(FVM_Context *context, FVM_Object *field, size_t bytes, size_t first, size_t last,
    const FVM_TextHTMLRun &paint, unsigned changes, FVM_Object *&state)
{
    state = 0;
    if (first > last || last > bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!changes || first == last)
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_TextHTMLRun> old, next;
    const FVM_Result result = fvm_text_html_runs(field, bytes, old);
    if (result != FVM_OK)
    {
        return result;
    }
    if (old.empty())
    {
        if (paint.rgb == FVM_TEXT_HTML_DEFAULT_RGB && paint.underline == FVM_TEXT_UNDERLINE_INHERIT)
        {
            return FVM_OK;
        }
        const FVM_TextHTMLRun plain = {0, bytes, FVM_TEXT_HTML_DEFAULT_RGB, FVM_TEXT_UNDERLINE_INHERIT, 0,
            fvm_detail::string(), 0};
        old.push_back(plain);
    }
    bool changed = false;
    for (size_t i = 0; i < old.size(); ++i)
    {
        const FVM_TextHTMLRun &part = old[i];
        const size_t begin = part.first > first ? part.first : first;
        const size_t end = part.last < last ? part.last : last;
        if (begin >= end)
        {
            range(next, part.first, part.last, part);
            continue;
        }
        FVM_TextHTMLRun current = part;
        if (changes & FVM_TEXT_PAINT_COLOR)
        {
            current.rgb = paint.rgb;
        }
        if (changes & FVM_TEXT_PAINT_UNDERLINE)
        {
            current.underline = paint.underline;
        }
        if (changes & FVM_TEXT_PAINT_SIZE)
        {
            current.size = paint.size;
        }
        if (changes & FVM_TEXT_PAINT_FACE)
        {
            current.face = paint.face;
        }
        if (changes & FVM_TEXT_PAINT_BOLD)
        {
            current.variant &= ~FVM_TEXT_FONT_BOLD;
        }
        if (changes & FVM_TEXT_PAINT_ITALIC)
        {
            current.variant &= ~FVM_TEXT_FONT_ITALIC;
        }
        changed = changed || current.rgb != part.rgb || current.underline != part.underline ||
            !fvm_text_html_same_font(current, part);
        range(next, part.first, begin, part);
        range(next, begin, end, current);
        range(next, end, part.last, part);
    }
    return changed ? store(context, next, state) : FVM_OK;
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
void fvm_text_range_publish(FVM_Object *field, FVM_Object *state)
{
    if (state)
    {
        field->properties[FVM_TEXT_HTML_STATE] = object(state);
    }
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_replace(FVM_Context *context, FVM_Object *field, size_t bytes,
    size_t first, size_t last, size_t inserted, FVM_Object *&state,
    const fvm_detail::vector<FVM_TextHTMLRun> *insert_runs)
{
    state = 0;
    if (!insert_runs && field->properties.find(FVM_TEXT_HTML_STATE) == field->properties.end())
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_TextHTMLRun> old, next;
    const FVM_Result result = fvm_text_html_runs(field, bytes, old);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_TextHTMLRun plain = {0, bytes, FVM_TEXT_HTML_DEFAULT_RGB, FVM_TEXT_UNDERLINE_INHERIT, 0,
        fvm_detail::string(), 0};
    if (insert_runs && old.empty() && bytes)
    {
        old.push_back(plain);
    }
    const FVM_TextHTMLRun *inherited = old.empty() ? &plain : &old.back();
    size_t i = 0;
    for (; i < old.size() && old[i].last <= first; ++i)
    {
        range(next, old[i].first, old[i].last, old[i]);
    }
    if (i < old.size())
    {
        const FVM_TextHTMLRun &part = old[i];
        range(next, part.first, first, part);
        inherited = &part;
    }
    if (insert_runs)
    {
        for (size_t j = 0; j < insert_runs->size(); ++j)
        {
            const FVM_TextHTMLRun &part = (*insert_runs)[j];
            range(next, first + part.first, first + part.last, part);
        }
    }
    else
    {
        range(next, first, first + inserted, *inherited);
    }
    for (size_t i = 0; i < old.size(); ++i)
    {
        if (old[i].last > last)
        {
            const size_t start = old[i].first < last ? last : old[i].first;
            range(next, first + inserted + (start - last), first + inserted + (old[i].last - last), old[i]);
        }
    }
    return store(context, next, state);
}


#include "text_html_get.inc"
