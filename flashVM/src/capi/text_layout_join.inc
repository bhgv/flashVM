/* Copyright (c) 2026 bhgv
 * EN: Compose independently shaped spans and stack positioned lines.
 * RU: Соединение сформированных участков и размещённых строк.
 */


/* EN: Copy positioned glyphs and winding information into the candidate layout.
 * The source still owns its outlines until the assembly succeeds.
 * RU: Скопировать глифы и направление обхода в новую раскладку.
 * Исходная раскладка хранит контуры до успешного завершения сборки. */
static FVM_Result append_positioned(FVM_TextLayout &target, const FVM_TextLayout &source, double x, double y,
    size_t byte, size_t line)
{
    for (size_t j = 0; j < source.glyphs.size(); ++j)
    {
        FVM_TextLayoutGlyph glyph = source.glyphs[j];
        glyph.x += x;
        glyph.y += y;
        glyph.line = line;
        glyph.shaped.cluster += static_cast<unsigned int>(byte);
        const FVM_Affine place = {1, 0, 0, 1, glyph.x, glyph.y};
        const FVM_Result result = fvm_path_append(target.path, source.outlines[j], &place);
        if (result != FVM_OK)
        {
            return result;
        }
        target.glyphs.push_back(glyph);
    }
    if (target.underline_winding != FVM_TEXT_LAYOUT_WINDING_NONE &&
        source.underline_winding != FVM_TEXT_LAYOUT_WINDING_NONE && source.underline_winding != target.underline_winding)
    {
        target.underline_conflict = true;
    }
    else if (source.underline_winding != FVM_TEXT_LAYOUT_WINDING_NONE)
    {
        target.underline_winding = source.underline_winding;
    }
    target.underline_conflict = target.underline_conflict || source.underline_conflict;
    return FVM_OK;
}


/* EN: Move the outlines into already allocated target slots starting at glyph.
 * RU: Передать контуры в выделенные ячейки target начиная с glyph. */
static void take_outlines(FVM_TextLayout &target, FVM_TextLayout &source, size_t &glyph)
{
    for (size_t j = 0; j < source.outlines.size(); ++j)
    {
        target.outlines[glyph++] = source.outlines[j];
        source.outlines[j] = 0;
    }
}


/* EN/RU: See text_layout_internal.hpp. / См. text_layout_internal.hpp. */
FVM_Result fvm_text_layout_join_line(FVM_TextLayout *const *segments, size_t count, FVM_TextLayout **out)
{
    *out = 0;
    FVM_TextLayoutLine line = {};
    line.direction = FVM_TEXT_LTR;
    double descent = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_TextLayout &segment = *segments[i];
        if (segment.lines.size() != 1 || segment.lines.front().direction != FVM_TEXT_LTR)
        {
            return FVM_UNSUPPORTED;
        }
        const FVM_TextLayoutLine &part = segment.lines.front();
        const double below = segment.metrics.height - part.baseline;
        line.baseline = line.baseline < part.baseline ? part.baseline : line.baseline;
        descent = descent < below ? below : descent;
        line.byte_end += part.byte_end;
        line.glyph_count += part.glyph_count;
        line.advance += part.advance;
    }
    if (!count || line.glyph_count > FVM_TEXT_LAYOUT_MAX_GLYPHS || line.advance > FVM_TEXT_LAYOUT_MAX_EXTENT ||
        line.baseline + descent > FVM_TEXT_LAYOUT_MAX_EXTENT)
    {
        return FVM_UNSUPPORTED;
    }
    line.byte_next = line.byte_end;
    try
    {
        LayoutOwner joined;
        joined.value = new FVM_TextLayout;
        FVM_TextLayout &layout = *joined.value;
        FVM_Result result = fvm_path_create(&layout.path);
        if (result != FVM_OK)
        {
            return result;
        }
        double x = 0;
        size_t byte = 0;
        for (size_t i = 0; i < count; ++i)
        {
            const FVM_TextLayout &segment = *segments[i];
            const FVM_TextLayoutLine &part = segment.lines.front();
            result = append_positioned(layout, segment, x, line.baseline - part.baseline, byte, 0);
            if (result != FVM_OK)
            {
                return result;
            }
            x += part.advance;
            byte += part.byte_end;
        }
        result = fvm_path_bounds(layout.path, &layout.metrics.ink);
        if (result != FVM_OK)
        {
            return result;
        }
        layout.lines.push_back(line);
        layout.metrics.line_count = 1;
        layout.metrics.glyph_count = line.glyph_count;
        layout.metrics.advance_width = line.advance;
        layout.metrics.height = line.baseline + descent;
        layout.outlines.resize(line.glyph_count);
        size_t glyph = 0;
        for (size_t i = 0; i < count; ++i)
        {
            take_outlines(layout, *segments[i], glyph);
        }
        *out = joined.value;
        joined.value = 0;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See text_layout_internal.hpp. / См. text_layout_internal.hpp. */
FVM_Result fvm_text_layout_join_lines(const FVM_TextLayoutPositionedLine *lines, size_t count, double leading,
    FVM_TextLayout **out)
{
    *out = 0;
    try
    {
        LayoutOwner joined;
        joined.value = new FVM_TextLayout;
        FVM_TextLayout &layout = *joined.value;
        FVM_Result result = fvm_path_create(&layout.path);
        if (result != FVM_OK)
        {
            return result;
        }
        double top = 0;
        size_t first = 0;
        for (size_t i = 0; i < count; ++i)
        {
            const FVM_TextLayout &source = *lines[i].layout;
            if (source.lines.size() != 1 || source.glyphs.size() > FVM_TEXT_LAYOUT_MAX_GLYPHS - layout.glyphs.size())
            {
                return FVM_UNSUPPORTED;
            }
            FVM_TextLayoutLine line = source.lines.front();
            line.byte_start += first;
            line.byte_end += first;
            line.byte_next = lines[i].next;
            line.glyph_start = layout.glyphs.size();
            line.x += lines[i].x;
            line.baseline += top;
            if (i && line.baseline <= layout.lines.back().baseline)
            {
                return FVM_UNSUPPORTED;
            }
            layout.metrics.height = top + source.metrics.height;
            if (layout.metrics.height > FVM_TEXT_LAYOUT_MAX_EXTENT)
            {
                return FVM_UNSUPPORTED;
            }
            result = append_positioned(layout, source, lines[i].x, top, first, i);
            if (result != FVM_OK)
            {
                return result;
            }
            layout.lines.push_back(line);
            if (line.advance > layout.metrics.advance_width)
            {
                layout.metrics.advance_width = line.advance;
            }
            first = line.byte_next;
            top = layout.metrics.height + leading;
        }
        result = fvm_path_bounds(layout.path, &layout.metrics.ink);
        if (result != FVM_OK)
        {
            return result;
        }
        layout.metrics.line_count = layout.lines.size();
        layout.metrics.glyph_count = layout.glyphs.size();
        layout.outlines.resize(layout.glyphs.size());
        size_t glyph = 0;
        for (size_t i = 0; i < count; ++i)
        {
            take_outlines(layout, *lines[i].layout, glyph);
        }
        *out = joined.value;
        joined.value = 0;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
