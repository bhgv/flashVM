/* Copyright (c) 2026 bhgv
 * EN: Shape trial and final lines with tracking and tab advances.
 * RU: Шейпинг пробных и итоговых строк с трекингом и табуляцией.
 * Included by text_layout_c.cpp / Включается в text_layout_c.cpp.
 */


#include "text_layout_aligned_tabs.inc"


/* EN: One contiguous scalar span with common face, script and bidi level.
 * RU: Непрерывный диапазон скаляров с общими шрифтом, письменностью и bidi. */
struct Segment
{
    size_t start;       /* Inclusive scalar / Включительное начало. */
    size_t end;         /* Exclusive scalar / Исключительный конец. */
    size_t rank;        /* First visual position / Первая визуальная позиция. */
    FriBidiLevel level; /* Embedding level / Уровень вложения. */
};

/* Reorder whole shaped segments rather than codepoints or individual glyphs:
 * combining marks and ligature clusters keep HarfBuzz's within-run ordering. */


/* Resolve source scalars for synthetic tabs and tracked character admission. */
static size_t justify_scalar(const Paragraph &, size_t, size_t, unsigned int);


/* EN: Shape [start,end) in paragraph p from text using font or actual face
 * spans, language and flags. spacing/indent/stops/stop_count/period are px
 * tracking, grid origin and tab specification. Consume budget of trial
 * scalars; return glyph records in visual order and their total advance.
 * exhausted flags recoverable tab extent failure. Partial outputs are scratch
 * on error; no fonts or text are retained.
 * RU: Сформировать [start,end) абзаца p из text шрифтом font или участками,
 * с language и flags. spacing/indent/stops/stop_count/period — трекинг в px,
 * начало сетки и табуляция. Расходовать budget пробных скаляров, вернуть
 * глифы в визуальном порядке и advance. exhausted — восстанавливаемый отказ
 * по размеру табуляции. При ошибке выходы временные; шрифт и текст не удерживать. */
static FVM_Result shape_line(FVM_Font *font,
                             const char *text,
                             const char *language,
                             const Paragraph &p,
                             size_t start,
                             size_t end,
                             unsigned int flags,
                             double spacing,
                             size_t &budget,
                             fvm_detail::vector<FVM_TextLayoutGlyph> &glyphs,
                             double &advance,
                             const double *stops,
                             size_t stop_count,
                             double indent,
                             double period,
                             bool *exhausted,
                             const FVM_TextTabAlignment *alignments)
{

    /* Computation / Вычисление и обновление состояния. */
    if (exhausted)
    {
        *exhausted = false;
    }
    bool tabbed = false; /* Synthetic records are normalized with prior tracking below. */
    glyphs.clear();
    advance = 0;
    if (start == end)
    {
        return FVM_OK;
    }
    if (end - start > budget)
    {
        return FVM_UNSUPPORTED;
    }
    budget -= end - start;

    /* Initialization / Инициализация локального состояния. */
    fvm_detail::vector<FriBidiLevel> levels = p.levels;
    fvm_detail::vector<FriBidiStrIndex> map(p.chars.size());
    for (size_t i = 0; i < map.size(); ++i)
    {
        map[i] = (FriBidiStrIndex)i;
    }
    if (!fribidi_reorder_line(0,
                              p.types.begin(),
                              (FriBidiStrIndex)(end - start),
                              (FriBidiStrIndex)start,
                              p.base,
                              levels.begin(),
                              0,
                              map.begin()))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<size_t> rank(p.chars.size());
    for (size_t i = start; i < end; ++i)
    {
        rank[(size_t)map[i]] = i;
    }
    fvm_detail::vector<Segment> segments;
    for (size_t i = start; i < end;)
    {
        Segment s;
        s.start = i;
        s.level = levels[i];
        s.rank = rank[i];
        const FVM_Font *face = glyph_font(p, s.start, font);
        for (++i; i < end && levels[i] == s.level && p.scripts[i] == p.scripts[s.start] &&
                  glyph_font(p, i, font) == face &&
                  p.chars[i] != FVM_TEXT_LAYOUT_TAB && p.chars[s.start] != FVM_TEXT_LAYOUT_TAB;
             ++i)
        {
            if (rank[i] < s.rank)
            {
                s.rank = rank[i];
            }
        }
        s.end = i;
        segments.push_back(s);
    }
    /* Reuse ranks to visit one segment at each of its distinct first visual positions. */
    for (size_t i = start; i < end; ++i)
    {
        rank[i] = segments.size();
    }
    for (size_t i = 0; i < segments.size(); ++i)
    {
        rank[segments[i].rank] = i;
    }
    const size_t first_byte = p.bytes[start], line_size = p.bytes[end] - first_byte;
    for (size_t n = start; n < end; ++n)
    {
        if (rank[n] == segments.size())
        {
            continue;
        }
        const Segment &s = segments[rank[n]];
        if (p.chars[s.start] == FVM_TEXT_LAYOUT_TAB)
        {
            if (glyphs.size() == FVM_TEXT_LAYOUT_MAX_GLYPHS)
            {
                return FVM_UNSUPPORTED;
            }
            FVM_TextLayoutGlyph tab;
            std::memset(&tab, 0, sizeof(tab));
            tab.shaped.cluster = (unsigned int)p.bytes[s.start];
            tab.x = advance;
            tab.bidi_level = (unsigned char)s.level;
            glyphs.push_back(tab);
            tabbed = true;
            continue;
        }
        RunOwner run;
        FVM_Result result = fvm_font_shape_segment_configured(glyph_font(p, s.start, font),
                                                              text + first_byte,
                                                              line_size,
                                                              p.bytes[s.start] - first_byte,
                                                              p.bytes[s.end] - p.bytes[s.start],
                                                              (s.level & 1) ? FVM_TEXT_RTL : FVM_TEXT_LTR,
                                                              p.scripts[s.start],
                                                              language,
                                                              flags,
                                                              &run.value);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < fvm_text_run_count(run.value); ++i)
        {
            FVM_TextLayoutGlyph g;
            std::memset(&g, 0, sizeof(g));
            result = fvm_text_run_get(run.value, i, &g.shaped);
            if (result != FVM_OK)
            {
                return result;
            }
            g.shaped.cluster += (unsigned int)first_byte;
            g.x = advance + g.shaped.x_offset;
            g.y = g.shaped.y_offset;
            g.bidi_level = (unsigned char)s.level;
            if (!(g.shaped.x_advance >= 0 && g.shaped.x_advance <= 1000000) || g.shaped.y_advance != 0)
            {
                return FVM_UNSUPPORTED;
            }
            advance += g.shaped.x_advance;
            if (!(advance <= 1000000) || glyphs.size() == FVM_TEXT_LAYOUT_MAX_GLYPHS)
            {
                return FVM_UNSUPPORTED;
            }
            glyphs.push_back(g);
        }
    }
    if (spacing != 0 && !tabbed)
    {
        /* Until complex-cluster tracking has a reference oracle, accept exactly
         * one glyph per scalar with unique source clusters. Never split a ligature
         * or silently add spacing inside a combining sequence. */
        if (glyphs.size() != end - start)
        {
            return FVM_UNSUPPORTED;
        }
        fvm_detail::vector<unsigned char> seen(end - start);
        std::memset(seen.begin(), 0, seen.size());
        for (size_t i = 0; i < glyphs.size(); ++i)
        {
            FVM_TextLayoutGlyph &g = glyphs[i];
            size_t low = start, high = end;
            while (low < high)
            {
                size_t middle = low + (high - low) / 2;
                if (p.bytes[middle] < g.shaped.cluster)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            if (low == end || p.bytes[low] != g.shaped.cluster || seen[low - start] ||
                !(g.shaped.x_advance + spacing >= 0))
            {
                return FVM_UNSUPPORTED;
            }
            seen[low - start] = 1;
            g.x += i * spacing;
            g.shaped.x_advance += spacing;
        }
        advance += glyphs.size() * spacing;
        if (!(advance >= 0 && advance <= FVM_TEXT_LAYOUT_MAX_EXTENT))
        {
            return FVM_UNSUPPORTED;
        }
    }
    if (tabbed)
    {
        /* Tracking still requires one independent glyph per scalar; no kerning or
         * ligature is silently split merely because a custom tab exists elsewhere. */
        if (spacing != 0 && glyphs.size() != end - start)
        {
            return FVM_UNSUPPORTED;
        }
        double shift = 0;
        fvm_detail::vector<unsigned char> seen(spacing != 0 ? end - start : 0);
        for (size_t i = 0; i < glyphs.size(); ++i)
        {
            FVM_TextLayoutGlyph &g = glyphs[i];
            size_t scalar = justify_scalar(p, start, end, g.shaped.cluster);
            if (scalar == end || p.bytes[scalar] != g.shaped.cluster ||
                (spacing != 0 && seen[scalar - start]))
            {
                return FVM_UNSUPPORTED;
            }
            if (spacing != 0)
            {
                seen[scalar - start] = 1;
            }
            g.x += shift;
            if (p.chars[scalar] == FVM_TEXT_LAYOUT_TAB)
            {
                double pen = g.x + indent;
                double target;
                const FVM_Result result = aligned_tab_target(text, p, scalar, end, glyphs,
                    i, pen, stops, stop_count, period, alignments, budget, target, exhausted);
                if (result != FVM_OK)
                {
                    return result;
                }
                g.shaped.x_advance = target - pen;
                shift += g.shaped.x_advance;
            }
            else
            {
                if (!(g.shaped.x_advance + spacing >= 0))
                {
                    return FVM_UNSUPPORTED;
                }
                g.shaped.x_advance += spacing;
                shift += spacing;
            }
        }
        advance += shift;
        if (!(advance >= 0 && advance <= FVM_TEXT_LAYOUT_MAX_EXTENT))
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}
