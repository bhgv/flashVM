/* Copyright (c) 2026 bhgv
 * EN: Position shaped LTR tab fields using their actual glyph advances.
 * RU: Разместить сформированные поля LTR по продвижениям настоящих глифов.
 */


/* EN: Measure one field's anchor. glyphs[first,last) are unshifted,
 * scalar/limit delimit its complete source in this trial line.
 * Charge token comparisons and cluster lookup to budget; reject a matching
 * token inside an inseparable cluster rather than interpolate geometry.
 * RU: Измерить привязку поля. glyphs[first,last) ещё не сдвинуты,
 * scalar/limit ограничивают его источник в пробной строке.
 * Учесть сравнения токена и поиск кластера в budget; совпадение внутри
 * неделимого кластера отклонить, а не угадывать геометрию. */
static FVM_Result tab_anchor(const char *text, const Paragraph &p,
    size_t scalar, size_t limit, const fvm_detail::vector<FVM_TextLayoutGlyph> &glyphs,
    size_t first, size_t last, double field_width, const FVM_TextTabAlignment &alignment,
    size_t &budget, double &anchor)
{
    if (alignment.anchor == FVM_TEXT_TAB_START)
    {
        anchor = 0;
        return FVM_OK;
    }
    if (alignment.anchor == FVM_TEXT_TAB_CENTER)
    {
        anchor = field_width / 2;
        return FVM_OK;
    }
    anchor = field_width;
    if (alignment.anchor != FVM_TEXT_TAB_DECIMAL || !alignment.token_size)
    {
        return FVM_OK;
    }
    for (size_t s = scalar; s < limit; ++s)
    {
        if (budget < alignment.token_size)
        {
            return FVM_UNSUPPORTED;
        }
        budget -= alignment.token_size;
        const size_t byte = p.bytes[s];
        if (alignment.token_size > p.bytes[limit] - byte ||
            std::memcmp(text + byte, alignment.token, alignment.token_size) != 0)
        {
            continue;
        }
        double pen = 0;
        for (size_t i = first; i < last; ++i)
        {
            if (!budget)
            {
                return FVM_UNSUPPORTED;
            }
            --budget;
            if (glyphs[i].shaped.cluster == byte)
            {
                anchor = pen;
                return FVM_OK;
            }
            pen += glyphs[i].shaped.x_advance;
        }
        return FVM_UNSUPPORTED;
    }
    return FVM_OK;
}


/* EN: Resolve one tab against explicit anchors and the periodic START tail.
 * pen includes indent; field scalars/glyphs end at next tab or trial end.
 * Skip stops that place the field start at or behind pen. Never place
 * negative tab advances. exhausted is set only for a recoverable grid miss.
 * RU: Разрешить табуляцию по явным привязкам и периодическому хвосту START.
 * pen включает отступ; поле заканчивается следующей табуляцией или концом
 * пробной строки. Пропустить позиции, ставящие начало поля не впереди pen.
 * Не допускать отрицательных продвижений. exhausted — только при промахе сетки. */
static FVM_Result aligned_tab_target(const char *text, const Paragraph &p,
    size_t scalar, size_t end, const fvm_detail::vector<FVM_TextLayoutGlyph> &glyphs,
    size_t index, double pen, const double *stops, size_t count, double period,
    const FVM_TextTabAlignment *alignments, size_t &budget, double &target, bool *exhausted)
{
    size_t candidate = 0;
    while (candidate < count && stops[candidate] <= pen)
    {
        ++candidate;
    }
    if (!alignments || candidate == count || alignments[candidate].anchor == FVM_TEXT_TAB_START)
    {
        if (fvm_text_next_tab(pen, stops, count, period, target))
        {
            return FVM_OK;
        }
    }
    else
    {
        size_t limit = scalar + 1;
        while (limit < end && p.chars[limit] != FVM_TEXT_LAYOUT_TAB)
        {
            ++limit;
        }
        size_t last = index + 1;
        double field_width = 0;
        while (last < glyphs.size() && glyphs[last].shaped.cluster < p.bytes[limit])
        {
            field_width += glyphs[last].shaped.x_advance;
            ++last;
        }
        for (; candidate < count; ++candidate)
        {
            if (!budget)
            {
                return FVM_UNSUPPORTED;
            }
            --budget;
            double anchor = 0;
            const FVM_Result result = tab_anchor(text, p, scalar + 1, limit, glyphs,
                index + 1, last, field_width, alignments[candidate], budget, anchor);
            if (result != FVM_OK)
            {
                return result;
            }
            const double start = stops[candidate] - anchor;
            if (start > pen)
            {
                target = start;
                return FVM_OK;
            }
        }
        /* The tail always uses START, even after an aligned explicit stop.
         * Хвост всегда использует START, в том числе после явной привязки. */
        const double tail_pen = count && pen < stops[count - 1] ? stops[count - 1] : pen;
        if (fvm_text_next_tab(tail_pen, stops, count, period, target))
        {
            return FVM_OK;
        }
    }
    if (exhausted)
    {
        *exhausted = true;
    }
    return FVM_UNSUPPORTED;
}
