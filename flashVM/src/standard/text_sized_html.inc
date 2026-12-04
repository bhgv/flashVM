/* Copyright (c) 2026 bhgv
 * EN: Shape HTML spans in their effective fonts, keeping the source byte ranges.
 * RU: Раскладка HTML со смешанными шрифтами и с исходными диапазонами байтов.
 */


/* [GC:] EN: Borrow the owner's managed markup, if present.
 * RU: Заимствовать управляемую разметку владельца, если она существует. */
static FVM_Object *field_markup(const Field &field)
{
    FVM_Object *html = 0;
    if (field.owner)
    {
        fvm_movieclip_storage::private_object(field.owner, FVM_TEXT_HTML_STATE, html);
    }
    return html;
}


/* EN: Own independent layouts until line composition takes their outlines.
 * RU: Владеть отдельными раскладками до передачи контуров при сборке строки. */
struct SizedSegments
{
    fvm_detail::vector<FVM_TextLayout *> layouts; /* Owned segment layouts in logical order. */


    /* EN: Release every retained segment. / RU: Освободить все удержанные сегменты. */
    ~SizedSegments()
    {
        for (size_t i = 0; i < layouts.size(); ++i)
        {
            fvm_text_layout_destroy(layouts[i]);
        }
    }
};


/* EN: Own each shaped line until transferred to the final field layout.
 * RU: Владеть раскладками строк до передачи результата для поля. */
struct SizedLines
{
    fvm_detail::vector<FVM_TextLayoutPositionedLine> lines; /* Shaped lines with absolute byte boundaries. */


    /* EN: Release temporary layouts. / RU: Освободить временные раскладки. */
    ~SizedLines()
    {
        for (size_t i = 0; i < lines.size(); ++i)
        {
            fvm_text_layout_destroy(lines[i].layout);
        }
    }
};


/* EN: Select the explicit HTML size in pixels, or inherit the field size.
 * RU: Выбрать абсолютный размер HTML в пикселях или наследовать размер поля. */
static double span_size(const FVM_TextHTMLRun &run, const Style &style)
{
    return run.size ? run.size : style.size;
}


/* EN: Effective font spans can share shaping across differences in paint.
 * RU: Участки с одинаковым шрифтом формируются вместе независимо от цвета. */
static bool same_span_font(const FVM_TextHTMLRun &a, const FVM_TextHTMLRun &b, const Style &style)
{
    const fvm_detail::string &family_a = a.face.empty() ? style.font : a.face;
    const fvm_detail::string &family_b = b.face.empty() ? style.font : b.face;
    return family_a == family_b && (a.variant | style.variant) == (b.variant | style.variant) &&
        span_size(a, style) == span_size(b, style);
}


/* [GC:] EN: Resolve run in the field's scope to update active. For device fonts,
 * fall back to the regular variant and then the base field source.
 * RU: Разрешить run в области поля для active. Для системных шрифтов
 * попробовать обычное начертание и затем основной шрифт поля. */
static FVM_Result select_span_style(FVM_Context *context, FVM_Object *catalog, bool embedded, const Style &base,
    const FVM_TextHTMLRun &run, Style &active)
{
    active.size = span_size(run, base);
    active.font = run.face.empty() ? base.font : run.face;
    active.variant = base.variant | run.variant;
    active.source_key = base.source_key;
    if (active.font == base.font && active.variant == base.variant)
    {
        return FVM_OK;
    }
    if (embedded)
    {
        return catalog ? select_scoped_style(context, catalog, active, true) : FVM_OK;
    }
    fvm_detail::string key = font_source_key(active.font.c_str(), active.font.size(), active.variant);
    if (active.variant && context->fonts.find(key) == context->fonts.end())
    {
        key = active.font;
    }
    if (context->fonts.find(key) != context->fonts.end())
    {
        active.source_key.swap(key);
    }
    return FVM_OK;
}


/* [GC:] EN: Shape text[first,end) at safe grapheme boundaries with one baseline.
 * Update the style cursor to the final segment. Return an owned layout on success.
 * RU: Разложить text[first,end) с общей базовой линией. Продвинуть указатель
 * стиля до последнего участка и при успехе вернуть отдельную раскладку. */
static FVM_Result build_sized_line(FVM_Context *context, FVM_Object *catalog, bool embedded, const Style &style,
    const char *text, size_t first, size_t end, const fvm_detail::vector<FVM_TextHTMLRun> &runs, size_t &run,
    FVM_TextLayout **out)
{
    *out = 0;
    while (run + 1 < runs.size() && runs[run].last <= first)
    {
        ++run;
    }
    Style active = style;
    SizedSegments parts;
    size_t at = first;
    do
    {
        const FVM_Result selected = select_span_style(context, catalog, embedded, style, runs[run], active);
        if (selected != FVM_OK)
        {
            return selected;
        }
        while (runs[run].last < end && same_span_font(runs[run], runs[run + 1], style))
        {
            ++run;
        }
        const size_t last = runs[run].last < end ? runs[run].last : end;
        if (parts.layouts.empty() && last == end)
        {
            return build_layout(context, active, text + at, last - at, 0, false, out, 0);
        }
        parts.layouts.push_back(0);
        const FVM_Result result = build_layout(context, active, text + at, last - at, 0, false, &parts.layouts.back(), 0);
        if (result != FVM_OK)
        {
            return result;
        }
        at = last;
        if (at < end)
        {
            ++run;
        }
    } while (at < end);
    return fvm_text_layout_join_line(parts.layouts.begin(), parts.layouts.size(), out);
}

#include "text_sized_wrap.inc"


/* EN: Find the next hard separator in validated text, treating CRLF as one.
 * RU: Найти разделитель строки в проверенном тексте, считая CRLF одним разделителем. */
static FVM_Result next_sized_line(const char *text, size_t size, size_t &end, size_t &next)
{
    while (next < size)
    {
        end = next;
        unsigned long codepoint;
        if (fvm_utf8_read(text, size, &next, &codepoint) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (fvm_text_layout_separator(codepoint))
        {
            if (codepoint == '\r' && next < size && text[next] == '\n')
            {
                ++next;
            }
            return FVM_OK;
        }
    }
    end = next;
    return FVM_OK;
}


/* [GC:] EN: Build mixed-font LTR lines from markup. Return a null layout
 * on success when regular shaping must handle the field.
 * RU: Разложить строки со смешанными шрифтами. При успехе с null
 * использовать обычную раскладку поля. */
static FVM_Result build_sized_layout(FVM_Context *context, FVM_Object *field, bool embedded, const Style &style,
    const char *text, size_t size, double width, bool multiline, FVM_Object *html, FVM_TextLayout **out)
{
    *out = 0;
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    const FVM_Result decoded = fvm_text_html_sized_runs(context, html, size, runs);
    if (decoded != FVM_OK || runs.empty())
    {
        return decoded;
    }
    if (width > 0)
    {
        width -= style.left_margin + style.right_margin + style.block_indent;
        if (width <= 0)
        {
            width = FVM_TEXT_FIELD_MIN_INNER_WIDTH;
        }
    }
    FVM_Object *catalog = fvm_text_catalog(field);
    SizedLines parts;
    size_t start = 0, run = 0;
    for (;;)
    {
        size_t end = start, next = start;
        const FVM_Result separated = next_sized_line(text, size, end, next);
        if (separated != FVM_OK || (!multiline && end != next))
        {
            return separated;
        }
        const FVM_Result result = layout_html_paragraph(context, catalog, embedded, style, text, start, end, next,
            width, runs, run, parts);
        if (result != FVM_OK)
        {
            return result == FVM_UNSUPPORTED ? FVM_OK : result;
        }
        if (end == size)
        {
            break;
        }
        start = next;
    }
    if (parts.lines.size() == 1 && parts.lines.front().x == 0)
    {
        *out = parts.lines.front().layout;
        parts.lines.front().layout = 0;
        return FVM_OK;
    }
    const FVM_Result joined = fvm_text_layout_join_lines(parts.lines.begin(), parts.lines.size(), style.leading, out);
    return joined == FVM_UNSUPPORTED ? FVM_OK : joined;
}
