/* Copyright (c) 2026 bhgv
 * EN: Measure and distribute paragraph space over visually ordered glyphs.
 * RU: Измерять и распределять пробелы между глифами в визуальном порядке.
 */


/* EN: Find the logical scalar for a glyph's source byte in [start, end).
 * RU: Найти логический символ по байту глифа в интервале [start, end). */
static size_t justify_scalar(const Paragraph &p, size_t start, size_t end, unsigned int cluster)
{
    while (start < end)
    {
        size_t middle = start + (end - start) / 2;
        if (p.bytes[middle] < cluster)
        {
            start = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    return start;
}


/* EN: Trim logical trailing spaces and distribute extra width after the final
 * visual tab. p and [start, end) describe the source. glyphs and advance are
 * updated in visual order. natural_out, when present, receives width before expansion.
 * A merged or missing space is unsupported.
 * RU: Удалить ширину конечных пробелов и распределить её после последней
 * видимой табуляции. p и [start, end) описывают текст, glyphs и advance
 * обновляются в зрительном порядке. natural_out при наличии получает ширину до
 * растяжения. Слитые или потерянные пробелы недопустимы. */
static FVM_Result justify_line(const Paragraph &p, size_t start, size_t end,
    fvm_detail::vector<FVM_TextLayoutGlyph> &glyphs, double width, bool expand, double &advance,
    double *natural_out = 0)
{
    size_t first = start, visible = end;
    while (first < end && p.chars[first] == FVM_TEXT_LAYOUT_JUSTIFY_SPACE)
    {
        ++first;
    }
    while (visible > start && p.chars[visible - 1] == FVM_TEXT_LAYOUT_JUSTIFY_SPACE)
    {
        --visible;
    }

    fvm_detail::vector<size_t> scalars(glyphs.size());
    fvm_detail::vector<unsigned char> spaces(end - start);
    size_t after_tab = 0;
    double natural = 0;
    for (size_t i = 0; i < glyphs.size(); ++i)
    {
        const FVM_TextLayoutGlyph &glyph = glyphs[i];
        const size_t scalar = justify_scalar(p, start, end, glyph.shaped.cluster);
        if (scalar == end || p.bytes[scalar] != glyph.shaped.cluster)
        {
            return FVM_UNSUPPORTED;
        }
        scalars[i] = scalar;
        if (p.chars[scalar] == FVM_TEXT_LAYOUT_JUSTIFY_SPACE)
        {
            if (spaces[scalar - start])
            {
                return FVM_UNSUPPORTED;
            }
            spaces[scalar - start] = 1;
        }
        if (p.chars[scalar] == FVM_TEXT_LAYOUT_TAB)
        {
            after_tab = i + 1;
            natural = glyph.x + glyph.shaped.x_advance;
        }
        else if (scalar < visible)
        {
            natural += glyph.shaped.x_advance;
        }
    }
    for (size_t scalar = start; scalar < end; ++scalar)
    {
        if (p.chars[scalar] == FVM_TEXT_LAYOUT_JUSTIFY_SPACE && !spaces[scalar - start])
        {
            return FVM_UNSUPPORTED;
        }
    }
    if (!(natural >= 0 && natural <= FVM_TEXT_LAYOUT_MAX_EXTENT))
    {
        return FVM_UNSUPPORTED;
    }

    size_t gaps = 0;
    for (size_t i = after_tab; i < glyphs.size(); ++i)
    {
        const size_t scalar = scalars[i];
        if (scalar > first && scalar < visible && p.chars[scalar] == FVM_TEXT_LAYOUT_JUSTIFY_SPACE)
        {
            ++gaps;
        }
    }
    const double extra = expand && gaps && width > natural ? (width - natural) / gaps : 0;
    double shift = 0;
    for (size_t i = 0; i < glyphs.size(); ++i)
    {
        FVM_TextLayoutGlyph &glyph = glyphs[i];
        const size_t scalar = scalars[i];
        glyph.x += shift;
        if (p.chars[scalar] == FVM_TEXT_LAYOUT_TAB)
        {
            glyph.shaped.x_advance -= shift;
            shift = 0;
        }
        else if (p.chars[scalar] == FVM_TEXT_LAYOUT_JUSTIFY_SPACE)
        {
            if (scalar >= visible)
            {
                shift -= glyph.shaped.x_advance;
                glyph.shaped.x_advance = 0;
            }
            else if (i >= after_tab && scalar > first)
            {
                glyph.shaped.x_advance += extra;
                shift += extra;
            }
        }
    }
    advance = extra > 0 ? width : natural;
    if (natural_out)
    {
        *natural_out = natural;
    }
    return FVM_OK;
}
