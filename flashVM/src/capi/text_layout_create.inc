/* Copyright (c) 2026 bhgv
 * EN: Assemble shaped paragraphs and image floats into a text layout.
 * RU: Собирать раскладку текста из сформированных абзацев и изображений.
 */
#include "text_layout_image_flow.inc"


/* EN: Inspect representation bytes before reading caller-supplied enums.
 * RU: Проверить байты представления перед чтением перечислений вызывающего. */
static bool valid_option_enums(const FVM_TextLayoutOptions *options)
{
    bool direction = false, alignment = false;
    for (int i = 0; i <= 2; ++i)
    {
        FVM_TextDirection candidate = (FVM_TextDirection)i;
        if (std::memcmp(&options->direction, &candidate, sizeof(candidate)) == 0)
        {
            direction = true;
        }
    }
    for (int i = 0; i <= (int)FVM_TEXT_ALIGN_JUSTIFY_ALL; ++i)
    {
        FVM_TextAlignment candidate = (FVM_TextAlignment)i;
        if (std::memcmp(&options->alignment, &candidate, sizeof(candidate)) == 0)
        {
            alignment = true;
        }
    }
    return direction && alignment;
}


/* EN: Build measured lines, retaining their glyphs, tab stops and floats.
 * RU: Создать измеренные строки, сохраняя глифы, точки табуляции и изображения. */
static FVM_Result create_tabs(FVM_Font *font,
                              const char *text,
                              size_t size,
                              const FVM_TextLayoutOptions *provided,
                              unsigned int flags,
                              double spacing,
                              double indent,
                              const double *stops,
                              size_t stop_count,
                              double period,
                              FVM_TextLayout **out,
                              const FVM_TextLayoutFaceSpan *faces = 0,
                              size_t face_count = 0,
                              double leading = 0,
                              const fvm_detail::vector<FVM_TextLayoutImage> *images = 0,
                              const FVM_TextTabAlignment *alignments = 0,
                              bool justify_block = false,
                              size_t first_byte = 0,
                              bool one_line = false)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if ((one_line && first_byte >= size) || (!one_line && first_byte != 0) ||
        !(period >= 0 && period <= FVM_TEXT_LAYOUT_MAX_EXTENT) || !valid_tab_stops(stops, stop_count) ||
        (flags & ~FVM_FONT_SHAPE_FLAGS) || !font ||
        !(spacing >= -FVM_TEXT_LAYOUT_MAX_SPACING && spacing <= FVM_TEXT_LAYOUT_MAX_SPACING) ||
        !(indent >= -FVM_TEXT_LAYOUT_MAX_INDENT && indent <= FVM_TEXT_LAYOUT_MAX_INDENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_TextLayoutOptions options = {0, 0, FVM_TEXT_AUTO, FVM_TEXT_ALIGN_START, 0};
    if (provided)
    {
        if (!valid_option_enums(provided))
        {
            return FVM_INVALID_ARGUMENT;
        }
        options = *provided;
    }
    if (!(options.max_width >= 0 && options.max_width <= 1000000) ||
        !(options.line_height >= 0 && options.line_height <= 1000000) || options.direction < FVM_TEXT_AUTO ||
        options.direction > FVM_TEXT_RTL || options.alignment < FVM_TEXT_ALIGN_LEFT ||
        options.alignment > FVM_TEXT_ALIGN_JUSTIFY_ALL)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool justified = options.alignment == FVM_TEXT_ALIGN_JUSTIFY ||
        options.alignment == FVM_TEXT_ALIGN_JUSTIFY_ALL;
    /* Tracking needs independently placed characters: suppress only optional
     * ligatures in both trial shaping and final lines. Required clusters still
     * pass through the existing unambiguous-cluster admission below. */
    if (spacing != 0)
    {
        flags |= FVM_FONT_SHAPE_NO_OPTIONAL_LIGATURES;
    }
    try
    {
        fvm_detail::vector<FriBidiChar> chars;
        fvm_detail::vector<size_t> bytes;
        FVM_Result result = decode(text, size, chars, bytes, stop_count != 0 || period > 0);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_FontMetrics metrics;
        result = fvm_font_metrics(font, &metrics);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!options.line_height)
        {
            options.line_height = metrics.line_height;
        }
        if (!(options.line_height > 0))
        {
            return FVM_UNSUPPORTED;
        }
        LayoutOwner layout;
        layout.value = new FVM_TextLayout;
        if (images)
        {
            layout.value->images = *images;
        }
        TextImageFlow flow(layout.value->images, options.max_width);
        result = fvm_path_create(&layout.value->path);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_detail::vector<char> line(size), grapheme(size);
        if (size)
        {
            result = fvm_text_breaks(text, size, options.language, line.begin(), 0, grapheme.begin());
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (!text)
        {
            text = "";
        }
        LayoutOutlineSlot outlines[FVM_TEXT_LAYOUT_OUTLINE_SLOTS] = {};
        size_t budget = 1000000, face_cursor = 0;
        double mixed_bottom = 0;
        for (size_t start = 0;;)
        {
            size_t end = start;
            while (end < chars.size() && !separator(chars[end]))
            {
                ++end;
            }
            size_t next = end;
            if (next < chars.size())
            {
                ++next;
                if (chars[end] == 13 && next < chars.size() && chars[next] == 10)
                {
                    ++next;
                }
            }
            // EN: Skip preceding hard paragraphs, but retain the entire current one.
            // RU: Пропустить прежние абзацы, но сохранить текущий полностью.
            if (one_line && next > end && bytes[next] <= first_byte)
            {
                start = next;
                continue;
            }
            Paragraph p;
            result = paragraph_init(p, chars, bytes, start, end, options.direction);
            if (result != FVM_OK)
            {
                return result;
            }
            const FVM_TextLayoutFaceSpan *paragraph_face = 0;
            if (faces)
            {
                paragraph_face = &face_at(faces, face_count, bytes[start], face_cursor);
                result = paragraph_faces(p, faces, face_count, face_cursor, grapheme);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            bool has_tabs = false;
            for (size_t i = 0; i < p.chars.size(); ++i)
            {
                if (p.chars[i] == FVM_TEXT_LAYOUT_TAB)
                {
                    has_tabs = true;
                }
            }
            if (has_tabs && justified && (!faces || alignments || one_line))
            {
                return FVM_UNSUPPORTED;
            }
            if ((!faces || alignments || one_line) && (has_tabs || indent != 0 || justified))
            {
                if (FRIBIDI_IS_RTL(p.base))
                {
                    return FVM_UNSUPPORTED;
                }
                for (size_t i = 0; i < p.levels.size(); ++i)
                {
                    if (p.levels[i] != 0)
                    {
                        return FVM_UNSUPPORTED;
                    }
                }
            }
            size_t line_start = 0;
            if (one_line)
            {
                while (line_start < p.chars.size() && p.bytes[line_start] < first_byte)
                {
                    ++line_start;
                }
                // EN: Do not start inside a scalar, grapheme or CRLF.
                // RU: Не начинать внутри скаляра, графемы или CRLF.
                if (p.bytes[line_start] != first_byte ||
                    (line_start && grapheme[first_byte - 1] != GRAPHEMEBREAK_BREAK))
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            do
            {
                size_t line_end;
                double offset = line_start == 0 && !p.chars.empty() ? indent : 0;
                FVM_TextLayoutOptions placed = options;
                double line_top = layout.value->lines.empty() ? 0 : mixed_bottom + leading;
                if (!layout.value->images.empty())
                {
                    TextImageLimits area;
                    result = flow.line(p.bytes[line_start], line_top, area, budget);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                    offset += area.left;
                    placed.max_width = area.right;
                }
                if (placed.max_width > 0)
                {
                    placed.max_width -= offset;
                    if (placed.max_width <= 0)
                    {
                        placed.max_width = FVM_TEXT_LAYOUT_MIN_WIDTH;
                    }
                    if (placed.max_width > FVM_TEXT_LAYOUT_MAX_EXTENT)
                    {
                        return FVM_UNSUPPORTED;
                    }
                }
                result = choose_line(font,
                                     text,
                                     options.language,
                                     p,
                                     line_start,
                                     placed.max_width,
                                     justified,
                                     flags,
                                     spacing,
                                     line,
                                     grapheme,
                                     budget,
                                     line_end,
                                     stops,
                                     stop_count,
                                     offset,
                                     period,
                                     alignments);
                if (result != FVM_OK)
                {
                    return result;
                }
                size_t next_byte = line_end == p.chars.size() ? bytes[next] : p.bytes[line_end];
                FVM_TextLayoutLineBox box = {metrics.ascent, metrics.descent,
                    options.line_height - metrics.ascent - metrics.descent, 0};
                double baseline = box.ascent + layout.value->lines.size() * options.line_height;
                if (paragraph_face)
                {
                    line_face_metrics(p, line_start, line_end, paragraph_face->metrics, box.ascent, box.descent);
                    box.leading = leading;
                    baseline = line_top + box.ascent;
                    if (!layout.value->lines.empty())
                    {
                        if (!(baseline > layout.value->lines.back().baseline))
                        {
                            return FVM_UNSUPPORTED;
                        }
                    }
                    mixed_bottom = baseline + box.descent;
                }
                result = append_line(*layout.value,
                                     outlines,
                                     font,
                                     text,
                                     placed,
                                     baseline,
                                     p,
                                     line_start,
                                     line_end,
                                     next_byte,
                                     flags,
                                     spacing,
                                     offset,
                                     budget,
                                     stops,
                                     stop_count,
                                     period,
                                     box.unjustified_advance,
                                     alignments,
                                     justify_block && next < chars.size());
                if (result != FVM_OK)
                {
                    return result;
                }
                layout.value->line_boxes.push_back(box);
                line_start = line_end;
            } while (!one_line && line_start < p.chars.size());
            if (one_line || end == chars.size())
            {
                break;
            }
            start = next;
        }
        layout.value->metrics.line_count = layout.value->lines.size();
        layout.value->metrics.glyph_count = layout.value->glyphs.size();
        layout.value->metrics.height =
            faces ? mixed_bottom :
                metrics.ascent + metrics.descent + (layout.value->lines.size() - 1) * options.line_height;
        if (!layout.value->images.empty())
        {
            result = flow.finish(size, mixed_bottom + leading, layout.value->metrics.height, budget);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (!(layout.value->metrics.height <= 1000000))
        {
            return FVM_UNSUPPORTED;
        }
        result = fvm_path_bounds(layout.value->path, &layout.value->metrics.ink);
        if (result != FVM_OK)
        {
            return result;
        }
        *out = layout.value;
        layout.value = 0;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
