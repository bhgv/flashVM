/* Copyright (c) 2026 bhgv
 * EN: Keep portable HTML spans and rebuild markup after text editing.
 * RU: Хранение переносимых участков HTML и восстановление разметки после правок.
 */
#include "text_html.hpp"
#include "text_constants.h"
#include "movieclip_storage.hpp"
#include "movieclip_state.hpp"
#include "flashvm/execution.h"
#include "flashvm/standard_text.h"
#include <cstdio>
#include <cstring>

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Add [first,last) with the supplied paint style to runs, coalescing neighbors.
 * RU: Добавить [first,last) с указанным оформлением в runs, объединяя соседей. */
void range(fvm_detail::vector<FVM_TextHTMLRun> &runs, size_t first, size_t last, const FVM_TextHTMLRun &style)
{
    if (first == last)
    {
        return;
    }
    if (!runs.empty() && runs.back().last == first && runs.back().rgb == style.rgb &&
        runs.back().underline == style.underline)
    {
        runs.back().last = last;
    }
    else
    {
        const FVM_TextHTMLRun value = {first, last, style.rgb, style.underline};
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


/* EN: Escape character data and preserve hard line breaks.
 * RU: Экранировать текстовые символы и сохранить явные переводы строк. */
void escape(fvm_detail::vector<char> &out, const char *text, size_t first, size_t last)
{
    for (size_t i = first; i < last; ++i)
    {
        switch (text[i])
        {
        case '&': literal(out, "&amp;"); break;
        case '<': literal(out, "&lt;"); break;
        case '>': literal(out, "&gt;"); break;
        case '\n': literal(out, "<br>"); break;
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
        unsigned version = context->swf_loaded ? context->swf_info.version : FVM_TEXT_HTML_TRIM_LEADING_MIN_VERSION;
        unsigned local = 0;
        if (context->avm1_base_clip && fvm_movieclip_movie_version(context, context->avm1_base_clip, &local) == FVM_OK)
        {
            if (local)
            {
                version = local;
            }
        }
        mode = version < FVM_TEXT_HTML_TRIM_LEADING_MIN_VERSION ?
            FVM_TEXT_HTML_CONDENSE_SPANS : FVM_TEXT_HTML_CONDENSE_LINES;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_prepare(FVM_Context *context, const FVM_Value &source, FVM_Value &plain, FVM_Object *&state,
    bool &kerning, FVM_TextHTMLMode mode)
{
    if (source.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<char> bytes;
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    FVM_Result result = fvm_text_html_parse(source.string, fvm_value_string_size(&source), bytes, runs, kerning, mode);
    if (result == FVM_OK)
    {
        result = store(context, runs, state);
    }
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


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_runs(FVM_Object *field, size_t bytes, fvm_detail::vector<FVM_TextHTMLRun> &runs)
{
    FVM_Object *state = 0;
    if (private_object(field, FVM_TEXT_HTML_STATE, state) != FVM_OK || !state)
    {
        return FVM_OK;
    }
    if (state->owner != field->owner || state->indexed.size() > FVM_TEXT_PATH_RANGE_LIMIT)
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
        if (!entry || entry->owner != field->owner || integer_field(entry, "first", (unsigned long)bytes, first) != FVM_OK ||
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
        const FVM_TextHTMLRun part = {first, last, rgb, underline};
        range(runs, first, last, part);
        previous = last;
    }
    return previous == bytes ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_format(FVM_Object *field, size_t bytes, size_t first, size_t last, unsigned long rgb,
    bool underline, FVM_Object *format)
{
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    const FVM_Result result = fvm_text_html_runs(field, bytes, runs);
    if (result != FVM_OK)
    {
        return result;
    }
    bool found = false;
    bool mixed_color = false;
    bool mixed_underline = false;
    unsigned long color = rgb;
    bool decoration = underline;
    for (size_t i = 0; i < runs.size() && runs[i].first < last; ++i)
    {
        const FVM_TextHTMLRun &part = runs[i];
        if (part.last <= first)
        {
            continue;
        }
        const unsigned long effective = part.rgb == FVM_TEXT_HTML_DEFAULT_RGB ? rgb : part.rgb;
        const bool decorated = fvm_text_range_underlined(part.underline, underline);
        if (found)
        {
            mixed_color = mixed_color || color != effective;
            mixed_underline = mixed_underline || decoration != decorated;
        }
        else
        {
            found = true;
            color = effective;
            decoration = decorated;
        }
    }
    if (found)
    {
        FVM_Value value;
        fvm_value_number(&value, color);
        if (mixed_color)
        {
            value.type = FVM_VALUE_NULL;
        }
        format->properties["color"] = value;
        fvm_value_boolean(&value, decoration);
        if (mixed_underline)
        {
            value.type = FVM_VALUE_NULL;
        }
        format->properties["underline"] = value;
    }
    return FVM_OK;
}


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
        const FVM_TextHTMLRun plain = {0, bytes, FVM_TEXT_HTML_DEFAULT_RGB, FVM_TEXT_UNDERLINE_INHERIT};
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
        changed = changed || current.rgb != part.rgb || current.underline != part.underline;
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
    size_t first, size_t last, size_t inserted, FVM_Object *&state)
{
    state = 0;
    if (field->properties.find(FVM_TEXT_HTML_STATE) == field->properties.end())
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_TextHTMLRun> old, next;
    const FVM_Result result = fvm_text_html_runs(field, bytes, old);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_TextHTMLRun plain = {0, 0, FVM_TEXT_HTML_DEFAULT_RGB, FVM_TEXT_UNDERLINE_INHERIT};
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
    range(next, first, first + inserted, *inherited);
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


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_get(FVM_Context *context, FVM_Object *field, const char *text, size_t size, bool underline,
    FVM_Value *out)
{
    FVM_TextHTMLMode mode;
    const FVM_Result allowed = fvm_text_html_mode(context, field, mode);
    if (allowed != FVM_OK || mode == FVM_TEXT_HTML_PLAIN)
    {
        return allowed == FVM_OK ? fvm_value_string_bytes(out, text, size) : allowed;
    }
    FVM_Object *state = 0;
    FVM_Value raw;
    if (private_object(field, FVM_TEXT_HTML_STATE, state) == FVM_OK && state &&
        fvm_movieclip_storage::field(state, "source", raw) == FVM_OK && raw.type == FVM_VALUE_STRING)
    {
        *out = raw;
        return FVM_OK;
    }
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    const FVM_Result result = fvm_text_html_runs(field, size, runs);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_detail::vector<char> markup;
    if (runs.empty())
    {
        if (underline && size)
        {
            literal(markup, "<u>");
        }
        escape(markup, text, 0, size);
        if (underline && size)
        {
            literal(markup, "</u>");
        }
    }
    for (size_t i = 0; i < runs.size(); ++i)
    {
        const bool color = runs[i].rgb != FVM_TEXT_HTML_DEFAULT_RGB;
        if (color)
        {
            char tag[32];
            std::sprintf(tag, "<font color=\"#%06lx\">", runs[i].rgb);
            literal(markup, tag);
        }
        const bool decorated = fvm_text_range_underlined(runs[i].underline, underline);
        if (decorated)
        {
            literal(markup, "<u>");
        }
        escape(markup, text, runs[i].first, runs[i].last);
        if (decorated)
        {
            literal(markup, "</u>");
        }
        if (color)
        {
            literal(markup, "</font>");
        }
    }
    return fvm_text_owned_bytes(context, markup.begin(), markup.size(), *out);
}
