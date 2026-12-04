/* Copyright (c) 2026 bhgv
 * EN: Map resolved font spans to paragraph scalars and measure each visual line.
 * RU: Сопоставлять шрифты символам абзаца и измерять отдельные строки.
 */


/* EN: Return the span covering byte, using the last font at end of text.
 * Advance the shared cursor through the ordered spans.
 * RU: Вернуть шрифт для byte или последний шрифт в конце текста.
 * Продвинуть общий указатель по упорядоченным диапазонам. */
static const FVM_TextLayoutFaceSpan &face_at(const FVM_TextLayoutFaceSpan *spans, size_t count,
    size_t byte, size_t &cursor)
{
    while (cursor + 1 < count && spans[cursor].last <= byte)
    {
        ++cursor;
    }
    return spans[cursor];
}


/* EN: Associate a font span with each logical codepoint. Use the existing
 * grapheme analysis to reject font switches inside clusters.
 * RU: Назначить шрифт каждой логической позиции. Не разрывать графемы
 * на границе смены шрифта. */
static FVM_Result paragraph_faces(Paragraph &p, const FVM_TextLayoutFaceSpan *spans, size_t count,
    size_t &cursor, const fvm_detail::vector<char> &grapheme)
{
    p.faces.resize(p.chars.size());
    for (size_t i = 0; i < p.chars.size(); ++i)
    {
        const FVM_TextLayoutFaceSpan &face = face_at(spans, count, p.bytes[i], cursor);
        if (face.last < p.bytes[i + 1] ||
            (i && &face != p.faces[i - 1] && grapheme[p.bytes[i] - 1] != GRAPHEMEBREAK_BREAK))
        {
            return FVM_UNSUPPORTED;
        }
        p.faces[i] = &face;
    }
    return FVM_OK;
}


/* EN: Borrow the effective font for scalar, or the uniform font when no spans exist.
 * RU: Заимствовать шрифт позиции scalar либо общий шрифт поля. */
static FVM_Font *glyph_font(const Paragraph &p, size_t scalar, FVM_Font *uniform)
{
    return p.faces.empty() ? uniform : p.faces[scalar]->font;
}


/* EN: Use the maximum above- and below-baseline extents of the line's fonts.
 * Empty lines use the supplied font at the paragraph position.
 * RU: Взять максимальные высоты шрифтов над и под базовой линией.
 * Для пустой строки использовать шрифт в позиции абзаца. */
static void line_face_metrics(const Paragraph &p, size_t first, size_t end,
    const FVM_FontMetrics &empty, double &ascent, double &descent)
{
    const FVM_FontMetrics &initial = first == end ? empty : p.faces[first]->metrics;
    ascent = initial.ascent;
    descent = initial.descent;
    for (size_t i = first + 1; i < end; ++i)
    {
        const FVM_FontMetrics &other = p.faces[i]->metrics;
        ascent = ascent < other.ascent ? other.ascent : ascent;
        descent = descent < other.descent ? other.descent : descent;
    }
}
