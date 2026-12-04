/* Copyright (c) 2026 bhgv
 * EN: Wrap mixed-font LTR paragraphs at Unicode line or grapheme breaks.
 * RU: Переносить строки со смешанными шрифтами по границам строк и графем.
 */

#define FVM_TEXT_HTML_WRAP_TRIAL_MAX_BYTES 1000000U /* Bound repeated shaping for pathological advances. */


/* EN: Attach an owned visual line to parts. Use width and align for its shift.
 * RU: Передать готовую строку в parts со сдвигом по width и align. */
static void add_html_line(SizedLines &parts, LayoutOwner &owner, size_t next, double advance,
    double width, FVM_TextAlignment align)
{
    const double spare = width > advance ? width - advance : 0;
    const double x = align == FVM_TEXT_ALIGN_RIGHT ? spare : align == FVM_TEXT_ALIGN_CENTER ? spare / 2 : 0;
    const FVM_TextLayoutPositionedLine line = {owner.layout, next, x};
    parts.lines.push_back(line);
    owner.layout = 0;
}


/* EN: Group glyph advances by source byte, then turn them into prefix sums.
 * RU: Сложить продвижения глифов по исходным байтам и накопить суммы. */
static FVM_Result html_advances(const FVM_TextLayout *layout, size_t glyphs, fvm_detail::vector<double> &prefix)
{
    for (size_t i = 0; i < glyphs; ++i)
    {
        FVM_TextLayoutGlyph glyph;
        const FVM_Result result = fvm_text_layout_glyph(layout, i, &glyph);
        if (result != FVM_OK)
        {
            return result;
        }
        prefix[glyph.shaped.cluster + 1U] += glyph.shaped.x_advance;
    }
    for (size_t i = 1; i < prefix.size(); ++i)
    {
        prefix[i] += prefix[i - 1];
    }
    return FVM_OK;
}


/* EN: Find a fitting word break after start. If the word overflows, split at
 * a grapheme end. Always allow one complete grapheme to overflow the width.
 * RU: Найти границу слова после start; длинное слово разбить по графемам.
 * Разрешить целой первой графеме выходить за пределы width. */
static size_t html_line_break(const fvm_detail::vector<double> &prefix, const char *safe, const char *line,
    size_t start, size_t bytes, double width)
{
    size_t fit = start, word = start;
    for (size_t end = start + 1; end <= bytes; ++end)
    {
        if (!safe[end - 1])
        {
            continue;
        }
        if (prefix[end] - prefix[start] > width)
        {
            if (fit == start)
            {
                fit = end;
            }
            break;
        }
        fit = end;
        if (line[end - 1] || end == bytes)
        {
            word = end;
        }
    }
    return word > start ? word : fit;
}


/* EN: Find an earlier word boundary, or the preceding grapheme within the line.
 * RU: Найти предыдущую границу слова или конец предшествующей графемы строки. */
static size_t earlier_html_break(size_t start, size_t end, const char *safe, const char *line)
{
    size_t grapheme = end;
    for (size_t i = end - 1; i > start; --i)
    {
        if (safe[i - 1])
        {
            if (line[i - 1])
            {
                return i;
            }
            if (grapheme == end)
            {
                grapheme = i;
            }
        }
    }
    return grapheme;
}


/* [GC:] EN: Shape one paragraph, re-shape each wrapped line and publish to parts.
 * Preserve text byte indexing at start/end and the hard separator through next.
 * RU: Сформировать абзац и повторить раскладку перенесённых строк для parts.
 * Сохранить исходные позиции start/end и явный разделитель до next. */
static FVM_Result layout_html_paragraph(FVM_Context *context, FVM_Object *catalog, bool embedded, const Style &style,
    const char *text, size_t start, size_t end, size_t next, double width,
    const fvm_detail::vector<FVM_TextHTMLRun> &runs, size_t &run, SizedLines &parts)
{
    const size_t bytes = end - start;
    bool unicode = false;
    for (size_t at = start; at < end; ++at)
    {
        const unsigned char byte = static_cast<unsigned char>(text[at]);
        if (byte < ' ' || byte == 0x7f)
        {
            return FVM_UNSUPPORTED;
        }
        unicode = unicode || byte > 0x7f;
    }
    fvm_detail::vector<char> safe(unicode || width ? bytes : 0);
    fvm_detail::vector<char> breaks(width ? bytes : 0);
    if (!safe.empty())
    {
        const FVM_Result result = fvm_text_layout_sized_breaks(text + start, bytes, safe.begin(),
            width ? breaks.begin() : 0);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = run + 1; i < runs.size() && runs[i].first < end; ++i)
        {
            if (runs[i].first > start && !safe[runs[i].first - start - 1] &&
                !same_span_font(runs[i - 1], runs[i], style))
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    LayoutOwner whole;
    size_t last_run = run;
    FVM_Result result = build_sized_line(context, catalog, embedded, style, text, start, end, runs, last_run, &whole.layout);
    FVM_TextLayoutMetrics metrics;
    if (result == FVM_OK)
    {
        result = fvm_text_layout_metrics(whole.layout, &metrics);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (!width || !bytes || metrics.advance_width <= width)
    {
        add_html_line(parts, whole, next, metrics.advance_width, width, style.alignment);
        run = last_run;
        return FVM_OK;
    }
    fvm_detail::vector<double> prefix(bytes + 1);
    result = html_advances(whole.layout, metrics.glyph_count, prefix);
    if (result != FVM_OK)
    {
        return result;
    }
    safe[bytes - 1] = 1;
    size_t pos = 0;
    size_t remaining = FVM_TEXT_HTML_WRAP_TRIAL_MAX_BYTES;
    while (pos < bytes)
    {
        size_t stop = html_line_break(prefix, safe.begin(), breaks.begin(), pos, bytes, width);
        for (;;)
        {
            LayoutOwner line;
            size_t cursor = run;
            if (stop - pos > remaining)
            {
                return FVM_UNSUPPORTED;
            }
            remaining -= stop - pos;
            result = build_sized_line(context, catalog, embedded, style, text, start + pos, start + stop,
                runs, cursor, &line.layout);
            if (result == FVM_OK)
            {
                result = fvm_text_layout_metrics(line.layout, &metrics);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            const size_t earlier = metrics.advance_width > width ?
                earlier_html_break(pos, stop, safe.begin(), breaks.begin()) : stop;
            if (earlier == stop)
            {
                add_html_line(parts, line, stop == bytes ? next : start + stop, metrics.advance_width, width, style.alignment);
                run = cursor;
                break;
            }
            stop = earlier;
        }
        pos = stop;
    }
    return FVM_OK;
}
