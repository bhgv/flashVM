/* Copyright (c) 2026 bhgv
 * EN: Expand authored glyph runs into the same owned vector model as DefineShape.
 * RU: Перенос авторских глифов в ту же векторную модель, что и у DefineShape.
 */
#include "font.hpp"
#include "geometry.hpp"

namespace
{


/* EN: Paint one glyph with its run's color, text matrix and current pen position.
 * Its parts are kept in one paint so counters (holes) and overlaps are preserved.
 * RU: Поместить глиф в позицию пера с матрицей и цветом строки. Части одного
 * глифа остаются в одной заливке, чтобы сохранить отверстия и перекрытия. */
FVM_Result append_glyph(const fvm_detail::vector<FVM_PathCommand> &glyph, const FVM_SWFShapePaint &style,
    const FVM_Affine &matrix, double scale, double x, double y, FVM_SWFShape &out)
{
    if (glyph.empty())
    {
        return FVM_OK;
    }
    out.paints.push_back(style);
    fvm_detail::vector<FVM_PathCommand> &commands = out.paints.back().commands;
    commands = glyph;
    for (size_t index = 0; index < commands.size(); ++index)
    {
        FVM_PathCommand &command = commands[index];
        if (command.verb == FVM_PATH_CLOSE)
        {
            continue;
        }
        unsigned int points = command.verb == FVM_PATH_QUADRATIC ? 2 : 1;
        for (unsigned int point = 0; point < points; ++point)
        {
            const double local_x = command.x[point] * scale + x;
            const double local_y = command.y[point] * scale + y;
            command.x[point] = matrix.xx * local_x + matrix.xy * local_y + matrix.x0;
            command.y[point] = matrix.yx * local_x + matrix.yy * local_y + matrix.y0;
            const double limit = FVM_SWF_SHAPE_TWIP_LIMIT / (double)FVM_SWF_TWIPS_PER_PIXEL;
            if (command.x[point] < -limit || command.x[point] > limit ||
                command.y[point] < -limit || command.y[point] > limit)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Result fvm_swf_read_static_text(const unsigned char *bytes, size_t size, unsigned int tag,
    FVM_SWFTextResources &resources, FVM_SWFShape &out, bool *deferred)
{
    if (deferred)
    {
        *deferred = false;
    }
    FVM_SWFReader reader(bytes, size);
    FVM_Affine matrix;
    out.id = (unsigned int)reader.integer(2);
    if (!out.id || !fvm_swf_read_rect(reader, out.bounds) || !fvm_swf_read_matrix(reader, matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int glyph_bits = (unsigned int)reader.integer(1);
    unsigned int advance_bits = (unsigned int)reader.integer(1);
    if (glyph_bits > FVM_SWF_TEXT_MAX_GLYPH_BITS || advance_bits > FVM_SWF_TEXT_MAX_ADVANCE_BITS)
    {
        return FVM_INVALID_ARGUMENT;
    }

    unsigned int font_id = 0;
    const FVM_SWFFont *font = 0;
    bool waiting = false;
    bool seen_text = false;
    double baseline = 0;
    out.static_text = true;
    out.text_matrix = matrix;
    FVM_SWFShapePaint style;
    unsigned long alpha = 255;
    double height = 0;
    double x = 0, y = 0, scale = 0;
    size_t commands = 0;
    while (reader.good())
    {
        unsigned int flags = (unsigned int)reader.integer(1);
        if (!flags)
        {
            if (!reader.finished())
            {
                break;
            }
            if (!waiting)
            {
                resources.text_commands += commands;
            }
            if (deferred)
            {
                *deferred = waiting;
            }
            return FVM_OK;
        }
        if (!(flags & FVM_SWF_TEXT_STYLE) || (flags & FVM_SWF_TEXT_RESERVED))
        {
            break;
        }
        if (flags & FVM_SWF_TEXT_HAS_FONT)
        {
            font_id = (unsigned int)reader.integer(2);
            typedef fvm_detail::map<unsigned long, FVM_SWFFont> FontMap;
            const FontMap::const_iterator local = resources.fonts.find(font_id);
            const FontMap::const_iterator imported = resources.imported_fonts.find(font_id);
            font = local != resources.fonts.end() ? &local->second :
                imported != resources.imported_fonts.end() ? &imported->second : 0;
            if (!font)
            {
                const fvm_detail::map<unsigned long, bool>::iterator linked = resources.import_ids.find(font_id);
                if (!deferred || linked == resources.import_ids.end())
                {
                    break;
                }
                linked->second = true;
                waiting = true;
                out.paints.clear();
                out.text.clear();
                out.text_glyphs.clear();
                out.text_fonts.clear();
            }
            else if (font->tag == FVM_SWF_TAG_DEFINE_FONT4)
            {
                return FVM_INVALID_ARGUMENT;
            }
            else if (!waiting)
            {
                out.text_fonts[font_id] = font->name;
            }
        }
        if (flags & FVM_SWF_TEXT_HAS_COLOR)
        {
            const unsigned long red = reader.integer(1);
            const unsigned long green = reader.integer(1);
            const unsigned long blue = reader.integer(1);
            style.rgb = (red << 16) | (green << 8) | blue;
            alpha = tag == FVM_SWF_TAG_DEFINE_TEXT2 ? reader.integer(1) : 255;
            style.alpha = alpha * 100.0 / 255.0;
        }
        if (flags & FVM_SWF_TEXT_HAS_X)
        {
            x = reader.signed_integer16() / (double)FVM_SWF_TWIPS_PER_PIXEL;
        }
        if (flags & FVM_SWF_TEXT_HAS_Y)
        {
            y = reader.signed_integer16() / (double)FVM_SWF_TWIPS_PER_PIXEL;
        }
        if (flags & FVM_SWF_TEXT_HAS_FONT)
        {
            const double units = font && font->tag == FVM_SWF_TAG_DEFINE_FONT3 ?
                FVM_SWF_FONT3_EM_UNITS : FVM_SWF_FONT_EM_UNITS;
            const unsigned long twips = reader.integer(2);
            height = twips / static_cast<double>(FVM_SWF_TWIPS_PER_PIXEL);
            scale = twips / units;
        }
        const unsigned int count = (unsigned int)reader.integer(1);
        if (!reader.good() || (!font_id && count))
        {
            break;
        }
        if (count && !waiting && seen_text && y != baseline)
        {
            out.text.push_back(10);
        }
        if (count)
        {
            seen_text = true;
            baseline = y;
        }
        for (unsigned int index = 0; index < count; ++index)
        {
            size_t glyph_id = (size_t)reader.bits(glyph_bits);
            double advance = reader.signed_bits(advance_bits) / (double)FVM_SWF_TWIPS_PER_PIXEL;
            if (!reader.good() || (font && glyph_id >= font->glyphs.size()))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (waiting)
            {
                continue;
            }
            if (out.text.size() >= FVM_SWF_TEXT_INSTANCE_COMMAND_LIMIT)
            {
                return FVM_OUT_OF_MEMORY;
            }
            const unsigned int code = glyph_id < font->codes.size() ? font->codes[glyph_id] : 0xfffd;
            out.text.push_back(static_cast<unsigned short>(code <= 0xffff ? code : 0xfffd));
            const bool layout = glyph_id < font->bounds.size();
            const FVM_SWFStaticGlyph metrics = {font_id, index, (alpha << 24) | style.rgb, x, y, height, advance,
                layout, layout ? font->bounds[glyph_id].y_min * scale : 0,
                layout ? font->bounds[glyph_id].y_max * scale : 0};
            out.text_glyphs.push_back(metrics);
            const fvm_detail::vector<FVM_PathCommand> &glyph = font->glyphs[glyph_id];
            if (glyph.size() > FVM_SWF_TEXT_INSTANCE_COMMAND_LIMIT - commands ||
                glyph.size() > FVM_SWF_TEXT_GLYPH_COMMAND_LIMIT - resources.text_commands - commands)
            {
                return FVM_OUT_OF_MEMORY;
            }
            FVM_Result result = append_glyph(glyph, style, matrix, scale, x, y, out);
            if (result != FVM_OK)
            {
                return result;
            }
            commands += glyph.size();
            x += advance;
        }
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN/RU: See font.hpp. / См. font.hpp. */
FVM_Result fvm_swf_read_text_settings(const unsigned char *bytes, size_t size, const FVM_SWFTextResources &resources)
{
    FVM_SWFReader reader(bytes, size);
    unsigned int id = (unsigned int)reader.integer(2);
    return size == FVM_SWF_CSM_RECORD_BYTES && resources.texts.find(id) != resources.texts.end() &&
        !(reader.integer(1) & FVM_SWF_CSM_RESERVED_FLAGS) && reader.skip(8) && !reader.integer(1) && reader.finished()
        ? FVM_OK : FVM_INVALID_ARGUMENT;
}
