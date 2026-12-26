/* Copyright (c) 2026 bhgv
 * EN: Reconstruct TextField HTML from managed formatting spans.
 * RU: Восстановление HTML поля TextField из управляемых диапазонов.
 */


#include <climits>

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
        const FVM_TextHTMLRun &run = runs[i];
        if (!run.face.empty())
        {
            literal(markup, "<font face=\"");
            escape(markup, run.face.c_str(), 0, run.face.size(), true);
            literal(markup, "\">");
        }
        if (runs[i].size)
        {
            /* EN: Allow one decimal digit per value bit plus markup and NUL.
             * RU: По десятичной цифре на бит плюс разметка и завершающий нуль. */
            char tag[sizeof("<font size=\"\">") + sizeof(unsigned long) * CHAR_BIT];
            std::sprintf(tag, "<font size=\"%lu\">", runs[i].size);
            literal(markup, tag);
        }
        const bool color = runs[i].rgb != FVM_TEXT_HTML_DEFAULT_RGB;
        if (color)
        {
            char tag[32];
            std::sprintf(tag, "<font color=\"#%06lx\">", runs[i].rgb);
            literal(markup, tag);
        }
        const bool decorated = fvm_text_range_underlined(runs[i].underline, underline);
        const bool bold = (run.variant & FVM_TEXT_FONT_BOLD) != 0;
        const bool italic = (run.variant & FVM_TEXT_FONT_ITALIC) != 0;
        if (bold)
        {
            literal(markup, "<b>");
        }
        if (italic)
        {
            literal(markup, "<i>");
        }
        if (decorated)
        {
            literal(markup, "<u>");
        }
        escape(markup, text, runs[i].first, runs[i].last);
        if (decorated)
        {
            literal(markup, "</u>");
        }
        if (italic)
        {
            literal(markup, "</i>");
        }
        if (bold)
        {
            literal(markup, "</b>");
        }
        if (color)
        {
            literal(markup, "</font>");
        }
        if (runs[i].size)
        {
            literal(markup, "</font>");
        }
        if (!run.face.empty())
        {
            literal(markup, "</font>");
        }
    }
    return fvm_text_owned_bytes(context, markup.begin(), markup.size(), *out);
}
