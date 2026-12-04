/* Copyright (c) 2026 bhgv
 * EN: Decode the color and line styles that precede SWF shape edges.
 * RU: Декодирование заливок и обводок перед рёбрами фигур SWF.
 */
#include "shape_styles.hpp"

namespace
{


/* EN: Read an RGB or RGBA solid into paint, with opaque alpha if omitted.
 * RU: Прочитать в paint заливку RGB или RGBA, по умолчанию непрозрачную. */
bool color(FVM_SWFReader &reader, bool rgba, FVM_SWFShapePaint &paint)
{
    unsigned long r = reader.integer(1), g = reader.integer(1), b = reader.integer(1);
    paint.rgb = (r << 16) | (g << 8) | b;
    paint.alpha = rgba ? reader.integer(1) * 100.0 / 255 : 100;
    return reader.good();
}


/* EN: Decode the gradient in reader using tag-specific modes and copy stops into paint.
 * RU: Прочитать режимы градиента с учётом tag и скопировать точки в paint. */
FVM_Result gradient(FVM_SWFReader &reader, unsigned int tag, FVM_SWFShapePaint &paint)
{
    if (!fvm_swf_read_matrix(reader, paint.gradient_matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long header = reader.integer(1);
    unsigned long count = header;
    if (tag == FVM_SWF_TAG_DEFINE_SHAPE4)
    {
        paint.gradient_spread = (unsigned int)(header >> FVM_SWF_GRADIENT_SPREAD_SHIFT);
        paint.gradient_interpolation =
            (unsigned int)((header >> FVM_SWF_GRADIENT_INTERPOLATION_SHIFT) & FVM_SWF_GRADIENT_MODE_MASK);
        count = header & FVM_SWF_GRADIENT_COUNT_MASK;
        if (paint.gradient_spread > FVM_GRADIENT_SPREAD_REPEAT ||
            paint.gradient_interpolation > FVM_GRADIENT_INTERPOLATION_LINEAR_RGB)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    unsigned long limit = tag == FVM_SWF_TAG_DEFINE_SHAPE4 ? FVM_GRADIENT_MAX_STOPS : FVM_SWF_LEGACY_GRADIENT_MAX_STOPS;
    if (!reader.good() || count < 1 || count > limit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned long i = 0; i < count; ++i)
    {
        FVM_SWFGradientStop stop;
        stop.ratio = (unsigned int)reader.integer(1);
        stop.color.r = (unsigned char)reader.integer(1);
        stop.color.g = (unsigned char)reader.integer(1);
        stop.color.b = (unsigned char)reader.integer(1);
        stop.color.a = (tag == FVM_SWF_TAG_DEFINE_SHAPE3 || tag == FVM_SWF_TAG_DEFINE_SHAPE4)
                           ? (unsigned char)reader.integer(1)
                           : 255;
        if (!reader.good() || (i && stop.ratio < paint.stops[i - 1].ratio))
        {
            return FVM_INVALID_ARGUMENT;
        }
        paint.stops.push_back(stop);
    }
    if (paint.gradient_type == FVM_SWF_FILL_FOCAL_GRADIENT)
    {
        unsigned long raw = reader.integer(2);
        if (!reader.good())
        {
            return FVM_INVALID_ARGUMENT;
        }
        long signed_value = raw & FVM_SWF_FOCAL_SIGN ? -(long)(FVM_SWF_FOCAL_MODULUS - raw) : (long)raw;
        paint.gradient_focal = signed_value / FVM_SWF_FOCAL_SCALE;
        /* The current ray sampler intentionally excludes degenerate circle-boundary origins. */
        if (paint.gradient_focal <= -FVM_GRADIENT_FOCAL_LIMIT || paint.gradient_focal >= FVM_GRADIENT_FOCAL_LIMIT)
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}


/* EN: Read a fill into paint using the tag layout, including painted strokes.
 * RU: Прочитать заливку в paint по формату tag, включая заливки обводок. */
FVM_Result fill(FVM_SWFReader &reader, unsigned int tag, FVM_SWFShapePaint &paint)
{
    unsigned long type = reader.integer(1);
    if (!reader.good())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (type == FVM_SWF_FILL_SOLID)
    {
        if (!color(reader, (tag == FVM_SWF_TAG_DEFINE_SHAPE3 || tag == FVM_SWF_TAG_DEFINE_SHAPE4), paint))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else if (type == FVM_SWF_FILL_LINEAR_GRADIENT || type == FVM_SWF_FILL_RADIAL_GRADIENT ||
             (tag == FVM_SWF_TAG_DEFINE_SHAPE4 && type == FVM_SWF_FILL_FOCAL_GRADIENT))
    {
        paint.gradient_type = (unsigned int)type;
        FVM_Result r = gradient(reader, tag, paint);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    else if (type >= FVM_SWF_FILL_BITMAP_REPEAT && type <= FVM_SWF_FILL_BITMAP_CLIPPED_NEAREST)
    {
        paint.bitmap_type = (unsigned int)type;
        paint.bitmap_id = (unsigned int)reader.integer(2);
        if (!paint.bitmap_id || !fvm_swf_read_matrix(reader, paint.bitmap_matrix))
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* Bitmap scales map pixel coordinates into SWF twips; translation is already in pixels.
         */
        paint.bitmap_matrix.xx /= 20;
        paint.bitmap_matrix.yx /= 20;
        paint.bitmap_matrix.xy /= 20;
        paint.bitmap_matrix.yy /= 20;
    }
    else
    {
        return FVM_UNSUPPORTED;
    }
    return FVM_OK;
}


} // namespace


/* EN/RU: See shape_styles.hpp. / См. shape_styles.hpp. */
FVM_Result fvm_swf_read_styles(FVM_SWFReader &reader,
                  unsigned int tag,
                  fvm_detail::vector<FVM_SWFShapePaint> &fills,
                  fvm_detail::vector<FVM_SWFShapePaint> &lines,
                  unsigned long &fill_count,
                  unsigned long &line_count)
{
    fill_count = reader.integer(1);
    if (fill_count == 255 && tag != FVM_SWF_TAG_DEFINE_SHAPE)
    {
        fill_count = reader.integer(2);
    }
    if (!reader.good())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fill_count > 4096 - fills.size())
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (unsigned long i = 0; i < fill_count; ++i)
    {
        FVM_SWFShapePaint paint;
        FVM_Result r = fill(reader, tag, paint);
        if (r != FVM_OK)
        {
            return r;
        }
        fills.push_back(paint);
    }
    line_count = reader.integer(1);
    if (line_count == 255 && tag != FVM_SWF_TAG_DEFINE_SHAPE)
    {
        line_count = reader.integer(2);
    }
    if (!reader.good())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (line_count > 4096 - lines.size())
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (unsigned long i = 0; i < line_count; ++i)
    {
        FVM_SWFShapePaint paint;
        paint.stroke = true;
        paint.width = reader.integer(2) / 20.0;
        if (tag == FVM_SWF_TAG_DEFINE_SHAPE4)
        { /* Decode both flag bytes in wire bit order, independently of host endianness. */
            unsigned long start_cap = reader.bits(FVM_SWF_LINESTYLE_KIND_BITS);
            unsigned long join = reader.bits(FVM_SWF_LINESTYLE_KIND_BITS);
            bool has_fill = reader.bits(1) != 0;
            bool no_h_scale = reader.bits(1) != 0;
            bool no_v_scale = reader.bits(1) != 0;
            bool pixel_hinting = reader.bits(1) != 0;
            unsigned long reserved = reader.bits(FVM_SWF_LINESTYLE_RESERVED_BITS);
            paint.no_close = reader.bits(1) != 0;
            unsigned long end_cap = reader.bits(FVM_SWF_LINESTYLE_KIND_BITS);
            reader.align();
            if (!reader.good() || reserved || start_cap == FVM_SWF_LINESTYLE_RESERVED_KIND ||
                join == FVM_SWF_LINESTYLE_RESERVED_KIND || end_cap == FVM_SWF_LINESTYLE_RESERVED_KIND)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (no_h_scale || no_v_scale || pixel_hinting)
            {
                return FVM_UNSUPPORTED;
            }
            paint.stroke_cap = (unsigned)start_cap;
            paint.stroke_end_cap = (unsigned)end_cap;
            paint.stroke_join = (unsigned)join;
            if (join == FVM_SWF_LINESTYLE_MITER)
            {
                const double limit = reader.integer(2) / FVM_SWF_LINESTYLE_MITER_SCALE;
                if (!reader.good())
                {
                    return FVM_INVALID_ARGUMENT;
                }
                paint.stroke_miter_limit = limit < FVM_STROKE_MITER_MIN_LIMIT ? FVM_STROKE_MITER_MIN_LIMIT : limit;
            }
            if (has_fill)
            {
                FVM_Result r = fill(reader, tag, paint);
                if (r != FVM_OK)
                {
                    return r;
                }
            }
            else if (!color(reader, true, paint))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        else if (!color(reader, tag == FVM_SWF_TAG_DEFINE_SHAPE3, paint))
        {
            return FVM_INVALID_ARGUMENT;
        }
        lines.push_back(paint);
    }
    return FVM_OK;
}
