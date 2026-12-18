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


/* EN: Keep the native font instances alive through shaping.
 * RU: Сохранять экземпляры нативных шрифтов до окончания раскладки. */
struct SizedFaces
{
    fvm_detail::vector<FVM_TextLayoutFaceSpan> spans; /* Owned native faces in logical order. */


    /* EN: Release open font instances after layout creation or a partial failure.
     * RU: Освободить открытые шрифты после раскладки или частичной ошибки. */
    ~SizedFaces()
    {
        for (size_t i = 0; i < spans.size(); ++i)
        {
            fvm_font_destroy(spans[i].font);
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
        return (catalog || context->avm2_font_registry) ? select_scoped_style(context, catalog, active, true) : FVM_OK;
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


/* [GC:] EN: Resolve one font per logical run and pass the full text through
 * the ordinary paragraph, bidi and wrap pipeline. A null result on success
 * requests the field's uniform fallback for an inadmissible span boundary.
 * RU: Разрешить шрифты логических диапазонов и передать весь текст общей
 * раскладке. При успехе с null использовать единый шрифт поля. */
static FVM_Result build_sized_layout(FVM_Context *context, FVM_Object *field, bool embedded, const Style &style,
    const char *text, size_t size, double width, bool multiline, FVM_Object *html, FVM_TextLayout **out)
{
    *out = 0;
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    FVM_Result result = fvm_text_html_sized_runs(context, html, size, runs);
    if (result != FVM_OK || runs.empty())
    {
        return result;
    }
    for (size_t byte = 0; !multiline && byte < size;)
    {
        unsigned long codepoint;
        if (fvm_utf8_read(text, size, &byte, &codepoint) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (fvm_text_layout_separator(codepoint))
        {
            return FVM_OK;
        }
    }

    SizedFaces faces;
    FVM_Object *catalog = fvm_text_catalog(field);
    Style active = style;
    for (size_t i = 0; i < runs.size(); ++i)
    {
        if (i && same_span_font(runs[i - 1], runs[i], style))
        {
            faces.spans.back().last = runs[i].last;
            continue;
        }
        result = select_span_style(context, catalog, embedded, style, runs[i], active);
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_TextLayoutFaceSpan empty = {runs[i].last, 0, FVM_FontMetrics()};
        faces.spans.push_back(empty);
        FVM_TextLayoutFaceSpan &face = faces.spans.back();
        result = open_font(context, active, &face.font);
        if (result == FVM_OK)
        {
            result = fvm_font_metrics(face.font, &face.metrics);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const double spacing = face.metrics.ascent + face.metrics.descent + style.leading;
        if (!finite_range(spacing, 1.0 / 64, FVM_TEXT_FIELD_MAX_EXTENT))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }

    const FVM_TextLayoutOptions options = field_text_options(style, width);
    double period = 0;
    if (style.tab_stops.empty() && std::memchr(text, FVM_TEXT_FIELD_TAB, size))
    {
        FontOwner font;
        result = open_font(context, style, &font.font);
        if (result == FVM_OK)
        {
            result = fvm_font_average_width(font.font, &period);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        period *= FVM_TEXT_FIELD_TAB_AVERAGE_MULTIPLIER;
        if (!(period > 0 && period <= FVM_TEXT_FIELD_MAX_EXTENT))
        {
            return FVM_UNSUPPORTED;
        }
    }
    fvm_detail::vector<FVM_TextLayoutImage> images;
    if (multiline && width > 0)
    {
        fvm_text_html_layout_images(html, images);
    }
    result = fvm_text_layout_create_spans(faces.spans.begin(), faces.spans.size(), text, size, &options,
        style.kerning ? 0 : FVM_FONT_SHAPE_NO_KERNING, style.letter_spacing, style.leading, style.indent,
        style.tab_stops.empty() ? 0 : style.tab_stops.begin(), style.tab_stops.size(), period, out, &images);
    return result == FVM_UNSUPPORTED ? FVM_OK : result;
}


/* EN: Report whether the current image dimensions differ from the cached layout.
 * RU: Сравнить текущие размеры изображений с сохранённой раскладкой. */
static bool html_image_sizes_changed(const Field &field)
{
    if (!field.multiline || !field.wrap || field.password)
    {
        return false;
    }
    const fvm_detail::vector<FVM_TextLayoutImage> &old = fvm_text_layout_images(*field.layout);
    fvm_detail::vector<FVM_TextLayoutImage> current;
    fvm_text_html_layout_images(field_markup(field), current);
    if (old.size() != current.size())
    {
        return true;
    }
    for (size_t i = 0; i < old.size(); ++i)
    {
        if (old[i].byte != current[i].byte || old[i].width != current[i].width || old[i].height != current[i].height)
        {
            return true;
        }
    }
    return false;
}
