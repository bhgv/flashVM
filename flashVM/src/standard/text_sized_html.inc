/* Copyright (c) 2026 bhgv
 * EN: Shape absolute HTML font sizes in a single unwrapped line.
 * RU: Раскладка абсолютных размеров шрифта HTML в строке без переноса.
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


/* EN: Select the explicit HTML size in pixels, or inherit the field size.
 * RU: Выбрать абсолютный размер HTML в пикселях или наследовать размер поля. */
static double span_size(const FVM_TextHTMLRun &run, const Style &style)
{
    return run.size ? run.size : style.size;
}


/* [GC:] EN: Shape left-to-right size runs using the field's selected face, with one
 * shared baseline. Return a null layout on success to leave other text to regular shaping.
 * RU: Разложить участки слева направо шрифтом поля на общей базовой линии.
 * При успехе с пустым результатом остальной текст обрабатывает обычная раскладка. */
static FVM_Result build_sized_line(FVM_Context *context, const Style &style, const char *text, size_t size,
    FVM_Object *html, FVM_TextLayout **out)
{
    *out = 0;
    if (html->properties.find(FVM_TEXT_HTML_SIZED) == html->properties.end())
    {
        return FVM_OK;
    }
    bool unicode = false;
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned char byte = static_cast<unsigned char>(text[i]);
        if (byte < ' ' || byte == 0x7f)
        {
            return FVM_OK;
        }
        unicode = unicode || byte > 0x7f;
    }
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    const FVM_Result decoded = fvm_text_html_sized_runs(context, html, size, runs);
    if (decoded != FVM_OK || runs.empty())
    {
        return decoded;
    }
    if (unicode)
    {
        fvm_detail::vector<char> safe(size);
        const FVM_Result result = fvm_text_layout_sized_breaks(text, size, safe.begin());
        if (result != FVM_OK)
        {
            return result == FVM_UNSUPPORTED ? FVM_OK : result;
        }
        for (size_t i = 1; i < runs.size(); ++i)
        {
            if (span_size(runs[i - 1], style) != span_size(runs[i], style) && !safe[runs[i].first - 1])
            {
                return FVM_OK;
            }
        }
    }
    SizedSegments parts;
    Style active = style;
    for (size_t i = 0; i < runs.size();)
    {
        const size_t start = runs[i].first;
        active.size = span_size(runs[i], style);
        do
        {
            ++i;
        } while (i < runs.size() && span_size(runs[i], style) == active.size);
        parts.layouts.push_back(0);
        const FVM_Result result = build_layout(context, active, text + start, runs[i - 1].last - start, 0,
            false, &parts.layouts.back(), 0);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const FVM_Result joined = fvm_text_layout_join_line(parts.layouts.begin(), parts.layouts.size(), out);
    return joined == FVM_UNSUPPORTED ? FVM_OK : joined;
}
