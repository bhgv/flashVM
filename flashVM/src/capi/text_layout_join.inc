/* Copyright (c) 2026 bhgv
 * EN: Compose one unwrapped line from independently shaped text sizes.
 * RU: Построение строки без переноса из раскладок текста разного размера.
 */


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
            const double y = line.baseline - part.baseline;
            for (size_t j = 0; j < segment.glyphs.size(); ++j)
            {
                FVM_TextLayoutGlyph glyph = segment.glyphs[j];
                glyph.x += x;
                glyph.y += y;
                glyph.shaped.cluster += static_cast<unsigned int>(byte);
                const FVM_Affine place = {1, 0, 0, 1, glyph.x, glyph.y};
                result = fvm_path_append(layout.path, segment.outlines[j], &place);
                if (result != FVM_OK)
                {
                    return result;
                }
                layout.glyphs.push_back(glyph);
            }
            if (layout.underline_winding != FVM_TEXT_LAYOUT_WINDING_NONE &&
                segment.underline_winding != FVM_TEXT_LAYOUT_WINDING_NONE &&
                segment.underline_winding != layout.underline_winding)
            {
                layout.underline_conflict = true;
            }
            else if (segment.underline_winding != FVM_TEXT_LAYOUT_WINDING_NONE)
            {
                layout.underline_winding = segment.underline_winding;
            }
            layout.underline_conflict = layout.underline_conflict || segment.underline_conflict;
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
            FVM_TextLayout &segment = *segments[i];
            for (size_t j = 0; j < segment.outlines.size(); ++j)
            {
                layout.outlines[glyph++] = segment.outlines[j];
                segment.outlines[j] = 0;
            }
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
