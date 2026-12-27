/* Copyright (c) 2026 bhgv
 * EN: Choose wrap boundaries and append measured lines.
 * RU: Выбор границ переноса и добавление измеренных строк.
 * Included by text_layout_c.cpp / Включается в text_layout_c.cpp.
 */


/* EN: Determine whether an exclusive scalar end is a legal line break.
 * RU: Проверить допустимость переноса на исключительной границе end. */
static bool allowed(const fvm_detail::vector<char> &breaks, const Paragraph &p, size_t end)
{
    return end == p.chars.size() || breaks[p.bytes[end] - 1] == LINEBREAK_ALLOWBREAK ||
           breaks[p.bytes[end] - 1] == LINEBREAK_MUSTBREAK;
}


/* EN: Choose an exclusive end from start in paragraph p. Shape trial ranges
 * with font/text/language/flags, width, justify, spacing and the tab grid
 * stops/stop_count/indent/period; line/grapheme contain Unicode byte breaks.
 * budget is shared trial work; end is usable only on FVM_OK.
 * RU: Выбрать исключительное окончание от start в p. Пробный шейпинг использует
 * font/text/language/flags, width, justify, spacing и сетку stops/stop_count/
 * indent/period; line/grapheme — границы Unicode по байтам. budget — общая
 * пробная работа; end действителен только при FVM_OK. */
static FVM_Result choose_line(FVM_Font *font,
                              const char *text,
                              const char *language,
                              const Paragraph &p,
                              size_t start,
                              double width,
                              bool justify,
                              unsigned int flags,
                              double spacing,
                              const fvm_detail::vector<char> &line,
                              const fvm_detail::vector<char> &grapheme,
                              size_t &budget,
                              size_t &end,
                              const double *stops,
                              size_t stop_count,
                              double indent,
                              double period,
                              const FVM_TextTabAlignment *alignments)
{
    end = p.chars.size();
    if (!width || start == end)
    {
        return FVM_OK;
    }

    /* Initialization / Инициализация локального состояния. */
    size_t last = start, first_overflow = end;
    fvm_detail::vector<FVM_TextLayoutGlyph> trial;
    for (size_t candidate = start + 1; candidate <= p.chars.size(); ++candidate)
    {
        if (!allowed(line, p, candidate))
        {
            continue;
        }
        double advance;
        bool exhausted = false;
        FVM_Result result = shape_line(font,
                                       text,
                                       language,
                                       p,
                                       start,
                                       candidate,
                                       flags,
                                       spacing,
                                       budget,
                                       trial,
                                       advance,
                                       stops,
                                       stop_count,
                                       indent,
                                       period,
                                       &exhausted,
                                       alignments);
        if (result != FVM_OK && !exhausted)
        {
            return result;
        }
        if (exhausted)
        {
            advance = FVM_TEXT_LAYOUT_MAX_EXTENT + 1;
        }
        if (justify && !exhausted)
        {
            result = justify_line(p, start, candidate, trial, 0, false, advance);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (advance > width)
        {
            first_overflow = candidate;
            break;
        }
        last = candidate;
    }
    if (last != start)
    {
        end = last;
        return FVM_OK;
    }
    /* An oversized word falls back to grapheme boundaries; never split a base
     * from its combining mark. A single oversized cluster still makes progress. */
    last = start;
    for (size_t candidate = start + 1; candidate <= first_overflow; ++candidate)
    {
        if (candidate != p.chars.size() && grapheme[p.bytes[candidate] - 1] != GRAPHEMEBREAK_BREAK)
        {
            continue;
        }
        double advance;
        bool exhausted = false;
        FVM_Result result = shape_line(font,
                                       text,
                                       language,
                                       p,
                                       start,
                                       candidate,
                                       flags,
                                       spacing,
                                       budget,
                                       trial,
                                       advance,
                                       stops,
                                       stop_count,
                                       indent,
                                       period,
                                       &exhausted,
                                       alignments);
        if (result != FVM_OK && !exhausted)
        {
            return result;
        }
        if (exhausted)
        {
            advance = FVM_TEXT_LAYOUT_MAX_EXTENT + 1;
        }
        if (justify && !exhausted)
        {
            result = justify_line(p, start, candidate, trial, 0, false, advance);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (advance > width)
        {
            end = last == start ? candidate : last;
            return FVM_OK;
        }
        last = candidate;
    }
    end = last == start ? first_overflow : last;
    return FVM_OK;
}


/* EN: The temporary index borrows exact font instances only during shaping.
 * RU: Временный индекс заимствует экземпляры шрифтов только во время шейпинга. */
struct LayoutOutlineSlot
{
    FVM_Font *font;            /* Resolved font at the actual size; null identifies a tab. */
    unsigned glyph;           /* Glyph ID within that font. */
    size_t index_plus_one;    /* One-based outline index, or zero when empty. */
};


/* EN: Admit one immutable outline. Repeated occurrences borrow its geometry and ink.
 * RU: Добавить неизменяемый контур. Повторные глифы используют его геометрию и границы. */
static FVM_Result layout_outline(FVM_TextLayout &layout, LayoutOutlineSlot *slots, FVM_Font *font,
    unsigned glyph, size_t &index)
{
    LayoutOutlineSlot &slot = slots[glyph % FVM_TEXT_LAYOUT_OUTLINE_SLOTS];
    if (slot.index_plus_one && slot.font == font && slot.glyph == glyph)
    {
        index = slot.index_plus_one - 1;
        return FVM_OK;
    }

    PathOwner path;
    double advance_x, advance_y;
    FVM_Result result = font ? fvm_font_glyph(font, glyph, &path.value, &advance_x, &advance_y)
                             : fvm_path_create(&path.value);
    int direction;
    if (result == FVM_OK)
    {
        result = outline_underline_direction(path.value, direction);
    }
    TextLayoutOutline outline = {path.value, {0, 0, 0, 0}};
    if (result == FVM_OK)
    {
        result = fvm_path_bounds(outline.path, &outline.ink);
    }
    if (result != FVM_OK)
    {
        return result;
    }

    if (direction != FVM_TEXT_LAYOUT_WINDING_NONE)
    {
        if (layout.underline_winding != FVM_TEXT_LAYOUT_WINDING_NONE && layout.underline_winding != direction)
        {
            layout.underline_conflict = true;
        }
        else
        {
            layout.underline_winding = direction;
        }
    }
    index = layout.outlines.size();
    layout.outlines.push_back(outline);
    path.value = 0;
    slot.font = font;
    slot.glyph = glyph;
    slot.index_plus_one = index + 1;
    return FVM_OK;
}


/* EN: Append one measured line and its glyphs to the owned layout.
 * more_block_text enables interword expansion at a nonfinal hard break in
 * the FTE block profile; false preserves public paragraph-relative behavior.
 * RU: Добавить измеренную строку и глифы во владеющую раскладку.
 * more_block_text растягивает непоследнюю строку с обязательным разрывом
 * в профиле блока FTE; false сохраняет публичное поведение по абзацам. */
static FVM_Result append_line(FVM_TextLayout &layout,
                              LayoutOutlineSlot *outlines,
                              FVM_Font *font,
                              const char *text,
                              const FVM_TextLayoutOptions &options,
                              double baseline,
                              const Paragraph &p,
                              size_t start,
                              size_t end,
                              size_t next,
                              unsigned int flags,
                              double spacing,
                              double indent,
                              size_t &budget,
                              const double *stops,
                              size_t stop_count,
                              double period,
                              double &natural,
                              const FVM_TextTabAlignment *alignments, bool more_block_text)
{

    /* Initialization / Инициализация локального состояния. */
    fvm_detail::vector<FVM_TextLayoutGlyph> glyphs;
    double advance;
    FVM_Result result = shape_line(font,
                                   text,
                                   options.language,
                                   p,
                                   start,
                                   end,
                                   flags,
                                   spacing,
                                   budget,
                                   glyphs,
                                   advance,
                                   stops,
                                   stop_count,
                                   indent,
                                   period,
                                   0,
                                   alignments);
    if (result != FVM_OK)
    {
        return result;
    }
    natural = advance;
    if (options.alignment == FVM_TEXT_ALIGN_JUSTIFY || options.alignment == FVM_TEXT_ALIGN_JUSTIFY_ALL)
    {
        const bool expand = end < p.chars.size() || more_block_text ||
            options.alignment == FVM_TEXT_ALIGN_JUSTIFY_ALL;
        result = justify_line(p, start, end, glyphs, options.max_width, expand, advance, &natural);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_TextLayoutLine line;


    /* Computation / Вычисление и обновление состояния. */
    std::memset(&line, 0, sizeof(line));
    line.byte_start = p.bytes[start];
    line.byte_end = p.bytes[end];
    line.byte_next = next;
    line.direction = FRIBIDI_IS_RTL(p.base) ? FVM_TEXT_RTL : FVM_TEXT_LTR;
    line.glyph_start = layout.glyphs.size();
    line.glyph_count = glyphs.size();
    line.advance = advance;
    line.baseline = baseline;
    if (!layout.lines.empty() && line.baseline < layout.lines.back().baseline)
    {
        layout.baselines_ordered = false;
    }
    if (!(line.baseline <= 1000000) || glyphs.size() > FVM_TEXT_LAYOUT_MAX_GLYPHS - layout.glyphs.size())
    {
        return FVM_UNSUPPORTED;
    }
    double available = options.max_width > advance ? options.max_width - advance : 0;
    if (options.alignment == FVM_TEXT_ALIGN_CENTER)
    {
        line.x = available / 2;
    }
    else if (options.alignment == FVM_TEXT_ALIGN_RIGHT ||
             (options.alignment == FVM_TEXT_ALIGN_START && line.direction == FVM_TEXT_RTL))
    {
        line.x = available;
    }
    line.x += indent; /* First-line offset is separate from glyph advance and alignment. */
    for (size_t i = 0; i < glyphs.size(); ++i)
    {
        FVM_TextLayoutGlyph g = glyphs[i];
        g.x += line.x;
        g.y += line.baseline;
        g.line = layout.lines.size();
        const size_t scalar = justify_scalar(p, start, end, g.shaped.cluster);
        const bool tab = scalar < end && p.chars[scalar] == FVM_TEXT_LAYOUT_TAB;
        if (!tab && !p.faces.empty() && scalar == end)
        {
            return FVM_UNSUPPORTED;
        }
        size_t outline_index;
        result = layout_outline(layout, outlines, tab ? 0 : glyph_font(p, scalar, font),
            tab ? 0 : g.shaped.glyph, outline_index);
        if (result != FVM_OK)
        {
            return result;
        }
        const TextLayoutOutline &outline = layout.outlines[outline_index];
        if (fvm_path_count(outline.path))
        {
            const double above = g.y - baseline + outline.ink.y_min;
            const double below = g.y - baseline + outline.ink.y_max;
            if (above < layout.ink_above)
            {
                layout.ink_above = above;
            }
            if (below > layout.ink_below)
            {
                layout.ink_below = below;
            }
        }
        FVM_Affine matrix = {1, 0, 0, 1, g.x, g.y};
        result = fvm_path_append(layout.path, outline.path, &matrix);
        if (result != FVM_OK)
        {
            return result;
        }
        layout.glyph_outlines.push_back(outline_index);
        layout.glyphs.push_back(g);
    }
    layout.lines.push_back(line);
    double extent = advance + indent; /* Intrinsic pen extent excludes alignment padding. */
    if (!(extent <= FVM_TEXT_LAYOUT_MAX_EXTENT))
    {
        return FVM_UNSUPPORTED;
    }
    if (extent > layout.metrics.advance_width)
    {
        layout.metrics.advance_width = extent;
    }
    return FVM_OK;
}
