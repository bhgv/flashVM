/* Copyright (c) 2026 bhgv
 * EN: Read paired colors, gradient stops, bitmap transforms and stroke styles.
 * RU: Чтение пар цветов, точек градиента, матриц изображений и стилей штрихов.
 */
#include "morph.hpp"
#include "flashvm/swf.h"

namespace
{


/* EN: Read a straight RGBA value. / RU: Прочитать цвет RGBA. */
FVM_RasterColor color(FVM_SWFReader &reader)
{
    FVM_RasterColor rgba;
    rgba.r = (unsigned char)reader.integer(1);
    rgba.g = (unsigned char)reader.integer(1);
    rgba.b = (unsigned char)reader.integer(1);
    rgba.a = (unsigned char)reader.integer(1);
    return rgba;
}


/* EN: Set the native solid style of one endpoint. / RU: Задать одноцветный стиль одной фигуры. */
void solid(FVM_SWFReader &reader, FVM_SWFShapePaint &paint)
{
    const FVM_RasterColor rgba = color(reader);
    paint.rgb = ((unsigned long)rgba.r << 16) | ((unsigned long)rgba.g << 8) | rgba.b;
    paint.alpha = rgba.a * 100.0 / 255.0;
}


/* EN: Read a paired ramp and preserve sorted positions at both endpoints.
 * RU: Прочитать парный градиент и сохранить порядок точек обеих фигур. */
FVM_Result gradient(FVM_SWFReader &reader, unsigned type, FVM_SWFMorphPaint &paint)
{
    if (!fvm_swf_read_matrix(reader, paint.start.gradient_matrix) ||
        !fvm_swf_read_matrix(reader, paint.end.gradient_matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned count = (unsigned)reader.integer(1);
    if (!count || count > FVM_GRADIENT_MAX_STOPS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    paint.start.gradient_type = paint.end.gradient_type = type;
    for (unsigned index = 0; index < count; ++index)
    {
        FVM_SWFGradientStop start, end;
        start.ratio = (unsigned)reader.integer(1);
        start.color = color(reader);
        end.ratio = (unsigned)reader.integer(1);
        end.color = color(reader);
        if (!reader.good() || (index && (start.ratio < paint.start.stops[index - 1].ratio ||
                                        end.ratio < paint.end.stops[index - 1].ratio)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        paint.start.stops.push_back(start);
        paint.end.stops.push_back(end);
    }
    if (type == FVM_SWF_FILL_FOCAL_GRADIENT)
    {
        paint.start.gradient_focal = reader.signed_integer16() / FVM_SWF_FOCAL_SCALE;
        paint.end.gradient_focal = reader.signed_integer16() / FVM_SWF_FOCAL_SCALE;
        if (paint.start.gradient_focal <= -FVM_GRADIENT_FOCAL_LIMIT ||
            paint.start.gradient_focal >= FVM_GRADIENT_FOCAL_LIMIT ||
            paint.end.gradient_focal <= -FVM_GRADIENT_FOCAL_LIMIT ||
            paint.end.gradient_focal >= FVM_GRADIENT_FOCAL_LIMIT)
        {
            return FVM_UNSUPPORTED;
        }
    }
    return reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Decode the paired fields of a morph fill. / RU: Прочитать парные поля заливки морфинга. */
FVM_Result fill(FVM_SWFReader &reader, bool extended, FVM_SWFMorphPaint &paint)
{
    const unsigned type = (unsigned)reader.integer(1);
    if (type == FVM_SWF_FILL_SOLID)
    {
        solid(reader, paint.start);
        solid(reader, paint.end);
    }
    else if (type == FVM_SWF_FILL_LINEAR_GRADIENT || type == FVM_SWF_FILL_RADIAL_GRADIENT ||
             (type == FVM_SWF_FILL_FOCAL_GRADIENT && extended))
    {
        return gradient(reader, type, paint);
    }
    else if (type >= FVM_SWF_FILL_BITMAP_REPEAT &&
             type <= (extended ? FVM_SWF_FILL_BITMAP_CLIPPED_NEAREST : FVM_SWF_FILL_BITMAP_CLIPPED))
    {
        paint.start.bitmap_id = paint.end.bitmap_id = (unsigned int)reader.integer(2);
        paint.start.bitmap_type = paint.end.bitmap_type = type;
        FVM_Affine *matrices[] = {&paint.start.bitmap_matrix, &paint.end.bitmap_matrix};
        for (unsigned index = 0; index < 2; ++index)
        {
            FVM_Affine &matrix = *matrices[index];
            if (!fvm_swf_read_matrix(reader, matrix))
            {
                return FVM_INVALID_ARGUMENT;
            }
            matrix.xx /= FVM_SWF_TWIPS_PER_PIXEL;
            matrix.yx /= FVM_SWF_TWIPS_PER_PIXEL;
            matrix.xy /= FVM_SWF_TWIPS_PER_PIXEL;
            matrix.yy /= FVM_SWF_TWIPS_PER_PIXEL;
        }
    }
    else
    {
        return FVM_UNSUPPORTED;
    }
    return reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Decode a paired stroke using the renderer's shared supported LineStyle2 options.
 * RU: Прочитать парный штрих с общими поддерживаемыми параметрами LineStyle2. */
FVM_Result line(FVM_SWFReader &reader, bool extended, FVM_SWFMorphPaint &paint)
{
    paint.start.stroke = paint.end.stroke = true;
    paint.start.width = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
    paint.end.width = reader.integer(2) / (double)FVM_SWF_TWIPS_PER_PIXEL;
    if (extended)
    {
        const unsigned cap = (unsigned)reader.bits(2);
        const unsigned join = (unsigned)reader.bits(2);
        const bool has_fill = reader.bits(1) != 0;
        const unsigned scale = (unsigned)reader.bits(FVM_SWF_LINESTYLE_SCALE_BITS);
        const bool pixel_hinting = reader.bits(1) != 0;
        const unsigned reserved = (unsigned)reader.bits(5);
        paint.start.no_close = paint.end.no_close = reader.bits(1) != 0;
        const unsigned end_cap = (unsigned)reader.bits(2);
        if (!reader.good() || reserved || cap == FVM_SWF_LINESTYLE_RESERVED_KIND ||
            join == FVM_SWF_LINESTYLE_RESERVED_KIND || end_cap == FVM_SWF_LINESTYLE_RESERVED_KIND)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (pixel_hinting)
        {
            return FVM_UNSUPPORTED;
        }
        paint.start.stroke_cap = paint.end.stroke_cap = cap;
        paint.start.stroke_end_cap = paint.end.stroke_end_cap = end_cap;
        paint.start.stroke_join = paint.end.stroke_join = join;
        paint.start.stroke_scale = paint.end.stroke_scale = scale;
        if (join == FVM_SWF_LINESTYLE_MITER)
        {
            const double limit = reader.integer(2) / FVM_SWF_LINESTYLE_MITER_SCALE;
            if (!reader.good())
            {
                return FVM_INVALID_ARGUMENT;
            }
            paint.start.stroke_miter_limit = paint.end.stroke_miter_limit =
                limit < FVM_STROKE_MITER_MIN_LIMIT ? FVM_STROKE_MITER_MIN_LIMIT : limit;
        }
        if (has_fill)
        {
            return fill(reader, extended, paint);
        }
    }
    solid(reader, paint.start);
    solid(reader, paint.end);
    return reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
}
}


/* EN/RU: See morph.hpp. / См. morph.hpp. */
FVM_Result fvm_swf_read_morph_styles(FVM_SWFReader &reader, bool extended, FVM_SWFMorphPaints &fills,
    FVM_SWFMorphPaints &lines)
{
    FVM_SWFMorphPaints *banks[] = {&fills, &lines};
    for (unsigned bank = 0; bank < 2; ++bank)
    {
        unsigned long count = reader.integer(1);
        if (count == 255)
        {
            count = reader.integer(2);
        }
        if (!reader.good())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (count > 4096)
        {
            return FVM_UNSUPPORTED;
        }
        for (unsigned long index = 0; index < count; ++index)
        {
            FVM_SWFMorphPaint paint;
            const FVM_Result result = bank ? line(reader, extended, paint) : fill(reader, extended, paint);
            if (result != FVM_OK)
            {
                return result;
            }
            banks[bank]->push_back(paint);
        }
    }
    return FVM_OK;
}
