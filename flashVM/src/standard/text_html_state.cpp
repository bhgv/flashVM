/* Copyright (c) 2026 bhgv
 * EN: Keep portable HTML spans and rebuild markup after text editing.
 * RU: Хранение переносимых участков HTML и восстановление разметки после правок.
 */
#include "text_html.hpp"
#include "text_constants.h"
#include "movieclip_storage.hpp"
#include "flashvm/standard_text.h"
#include <cstdio>
#include <cstring>

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Add a nonempty interval, coalescing adjacent equal colors.
 * RU: Добавить непустой диапазон, объединяя соседние одинаковые цвета. */
void range(fvm_detail::vector<FVM_TextHTMLRun> &runs, size_t first, size_t last, unsigned long rgb)
{
    if (first == last)
    {
        return;
    }
    if (!runs.empty() && runs.back().last == first && runs.back().rgb == rgb)
    {
        runs.back().last = last;
    }
    else
    {
        const FVM_TextHTMLRun value = {first, last, rgb};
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
FVM_Result fvm_text_html_prepare(FVM_Context *context, const FVM_Value &source, FVM_Value &plain, FVM_Object *&state,
    bool &kerning)
{
    if (source.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<char> bytes;
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    FVM_Result result = fvm_text_html_parse(source.string, fvm_value_string_size(&source), bytes, runs, kerning);
    if (result == FVM_OK)
    {
        result = store(context, runs, state);
    }
    if (result == FVM_OK)
    {
        FVM_Value raw;
        result = fvm_text_owned_bytes(context, source.string, fvm_value_string_size(&source), raw);
        if (result == FVM_OK)
        {
            state->properties["source"] = raw;
            result = fvm_text_owned_bytes(context, bytes.begin(), bytes.size(), plain);
        }
    }
    return result;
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
        range(runs, first, last, rgb);
        previous = last;
    }
    return previous == bytes ? FVM_OK : FVM_INVALID_ARGUMENT;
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
    unsigned long ink = old.empty() ? FVM_TEXT_HTML_DEFAULT_RGB : old[0].rgb;
    for (size_t i = 0; i < old.size() && old[i].first < first; ++i)
    {
        const FVM_TextHTMLRun &part = old[i];
        range(next, part.first, part.last < first ? part.last : first, part.rgb);
        ink = part.rgb;
    }
    range(next, first, first + inserted, ink);
    for (size_t i = 0; i < old.size(); ++i)
    {
        if (old[i].last > last)
        {
            const size_t start = old[i].first < last ? last : old[i].first;
            range(next, first + inserted + (start - last), first + inserted + (old[i].last - last), old[i].rgb);
        }
    }
    return store(context, next, state);
}


/* [GC:] EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_get(FVM_Context *context, FVM_Object *field, const char *text, size_t size, FVM_Value *out)
{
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
        escape(markup, text, 0, size);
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
        escape(markup, text, runs[i].first, runs[i].last);
        if (color)
        {
            literal(markup, "</font>");
        }
    }
    return fvm_text_owned_bytes(context, markup.begin(), markup.size(), *out);
}
