/* Copyright (c) 2026 bhgv
 * EN: Shape HTML font sizes in unwrapped lines, keeping the source byte ranges.
 * RU: Раскладка HTML с разными размерами без переноса и с исходными диапазонами байтов.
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
    fvm_detail::vector<FVM_TextLayoutHardLine> lines; /* Shaped lines with absolute byte boundaries. */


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


/* [GC:] EN: Shape one hard line in the selected face and join its size spans
 * on one baseline. Update the run cursor for the caller's next line.
 * RU: Разложить строку выбранным шрифтом на общей базовой линии.
 * Продвинуть указатель диапазонов для следующей строки. */
static FVM_Result build_sized_line(FVM_Context *context, const Style &style, const char *text,
    size_t first, size_t end, const fvm_detail::vector<FVM_TextHTMLRun> &runs, size_t &run, FVM_TextLayout **out)
{
    *out = 0;
    while (run + 1 < runs.size() && runs[run].last <= first)
    {
        ++run;
    }
    Style active = style;
    if (first == end)
    {
        active.size = span_size(runs[run], style);
        return build_layout(context, active, text + first, 0, 0, false, out, 0);
    }
    bool unicode = false;
    for (size_t i = first; i < end; ++i)
    {
        const unsigned char byte = static_cast<unsigned char>(text[i]);
        if (byte < ' ' || byte == 0x7f)
        {
            return FVM_UNSUPPORTED;
        }
        unicode = unicode || byte > 0x7f;
    }
    if (unicode)
    {
        fvm_detail::vector<char> safe(end - first);
        const FVM_Result result = fvm_text_layout_sized_breaks(text + first, end - first, safe.begin());
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = run + 1; i < runs.size() && runs[i].first < end; ++i)
        {
            if (span_size(runs[i - 1], style) != span_size(runs[i], style) && !safe[runs[i].first - first - 1])
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    SizedSegments parts;
    size_t at = first;
    while (at < end)
    {
        active.size = span_size(runs[run], style);
        while (runs[run].last < end && span_size(runs[run + 1], style) == active.size)
        {
            ++run;
        }
        const size_t last = runs[run].last < end ? runs[run].last : end;
        parts.layouts.push_back(0);
        const FVM_Result result = build_layout(context, active, text + at, last - at, 0,
            false, &parts.layouts.back(), 0);
        if (result != FVM_OK)
        {
            return result;
        }
        at = last;
        if (at < end)
        {
            ++run;
        }
    }
    return fvm_text_layout_join_line(parts.layouts.begin(), parts.layouts.size(), out);
}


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


/* [GC:] EN: Build mixed-size unwrapped lines from markup. Return a null layout
 * on success when regular shaping must handle the field.
 * RU: Разложить строки с разным размером без переноса. При успехе с null
 * использовать обычную раскладку поля. */
static FVM_Result build_sized_layout(FVM_Context *context, const Style &style, const char *text, size_t size,
    bool multiline, FVM_Object *html, FVM_TextLayout **out)
{
    *out = 0;
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    const FVM_Result decoded = fvm_text_html_sized_runs(context, html, size, runs);
    if (decoded != FVM_OK || runs.empty())
    {
        return decoded;
    }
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
        const FVM_TextLayoutHardLine part = {0, next};
        parts.lines.push_back(part);
        const FVM_Result result = build_sized_line(context, style, text, start, end, runs, run,
            &parts.lines.back().layout);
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
    if (parts.lines.size() == 1)
    {
        *out = parts.lines.front().layout;
        parts.lines.front().layout = 0;
        return FVM_OK;
    }
    const FVM_Result joined = fvm_text_layout_join_lines(parts.lines.begin(), parts.lines.size(), style.leading, out);
    return joined == FVM_UNSUPPORTED ? FVM_OK : joined;
}
