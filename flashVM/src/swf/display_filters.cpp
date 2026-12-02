/* Copyright (c) 2026 bhgv
 * EN: Decode the eight Flash 8 FILTERLIST record layouts.
 * RU: Декодирование восьми видов записей FILTERLIST Flash 8.
 */
#include "display_filters.hpp"
#include "../avm1/number_decode.hpp"
#include <cfloat>

#define FVM_SWF_FILTER_INNER 0x80U       /* Inner shadow, glow or bevel. */
#define FVM_SWF_FILTER_KNOCKOUT 0x40U    /* Remove source from filter composition. */
#define FVM_SWF_FILTER_COMPOSITE 0x20U   /* Keep unmasked source when applicable. */
#define FVM_SWF_FILTER_ON_TOP 0x10U      /* Full bevel style uses both inner and outer edges. */
#define FVM_SWF_FILTER_PASSES4 0x0fU     /* Pass count in bevel and gradient records. */
#define FVM_SWF_FILTER_PASSES5 0x1fU     /* Pass count in shadow and glow records. */
#define FVM_SWF_BLUR_RESERVED 0x07U      /* Unused low bits in a BlurFilter pass byte. */
#define FVM_SWF_BLUR_PASS_SHIFT 3U       /* BlurFilter pass count uses the high bits. */
#define FVM_SWF_CONV_RESERVED 0xfcU      /* Unused high bits in convolution flags. */
#define FVM_SWF_CONV_CLAMP 0x02U         /* Repeat edge colors in convolution. */
#define FVM_SWF_CONV_PRESERVE 0x01U      /* Preserve alpha in convolution. */
#define FVM_SWF_FILTER_FIXED_SCALE 65536.0 /* Units per signed FIXED value. */
#define FVM_SWF_FILTER_STRENGTH_SCALE 256.0 /* Units per unsigned FIXED8 value. */

namespace
{


/* EN: Read little-endian signed FIXED, independent of host integer narrowing.
 * RU: Прочитать знаковый FIXED в прямом порядке байтов без переполнения. */
double fixed(FVM_SWFReader &reader)
{
    const unsigned long bits = reader.integer(4);
    const double value = bits < 0x80000000UL ? (double)bits : (double)bits - 4294967296.0;
    return value / FVM_SWF_FILTER_FIXED_SCALE;
}


/* EN: Consume four consecutive straight color bytes.
 * RU: Прочитать четыре последовательных компонента цвета. */
FVM_RasterColor rgba(FVM_SWFReader &reader)
{
    FVM_RasterColor color;
    color.r = (unsigned char)reader.integer(1);
    color.g = (unsigned char)reader.integer(1);
    color.b = (unsigned char)reader.integer(1);
    color.a = (unsigned char)reader.integer(1);
    return color;
}


/* EN: Read bounded coefficients that can participate in arithmetic.
 * RU: Прочитать конечные коэффициенты для вычислений. */
bool coefficients(FVM_SWFReader &reader, unsigned count, fvm_detail::vector<double> &out)
{
    out.resize(count);
    for (unsigned index = 0; index < count; ++index)
    {
        out[index] = fvm_avm1_decode_float(reader.integer(4));
        if (!(out[index] >= -DBL_MAX && out[index] <= DBL_MAX))
        {
            return false;
        }
    }
    return reader.good();
}


/* EN: Read a convolution's dimensions, coefficients, edge color and channel flags.
 * RU: Прочитать размеры и коэффициенты свёртки, цвет границы и флаги каналов. */
FVM_Result convolution(FVM_SWFReader &reader, FVM_DisplayFilter &filter)
{
    filter.columns = (unsigned)reader.integer(1);
    filter.rows = (unsigned)reader.integer(1);
    if (!reader.good() || !filter.columns || !filter.rows)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (filter.columns > FVM_FILTER_MAX_KERNEL_AXIS || filter.rows > FVM_FILTER_MAX_KERNEL_AXIS)
    {
        return FVM_UNSUPPORTED;
    }
    filter.divisor = fvm_avm1_decode_float(reader.integer(4));
    filter.bias = fvm_avm1_decode_float(reader.integer(4));
    if (!(filter.divisor >= -DBL_MAX && filter.divisor <= DBL_MAX) ||
        !(filter.bias >= -DBL_MAX && filter.bias <= DBL_MAX) ||
        !coefficients(reader, filter.columns * filter.rows, filter.matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    filter.colors[0] = rgba(reader);
    const unsigned flags = (unsigned)reader.integer(1);
    filter.clamp = (flags & FVM_SWF_CONV_CLAMP) != 0;
    filter.preserve_alpha = (flags & FVM_SWF_CONV_PRESERVE) != 0;
    return reader.good() && !(flags & FVM_SWF_CONV_RESERVED) ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Read the paired colors and ratios of an authored light ramp.
 * RU: Прочитать цвета и соответствующие позиции градиента эффекта. */
FVM_Result colors(FVM_SWFReader &reader, FVM_DisplayFilter &filter, bool gradient)
{
    if (!gradient)
    {
        filter.colors[0] = rgba(reader);
        if (filter.kind == FVM_FILTER_BEVEL)
        {
            filter.colors[1] = rgba(reader);
        }
        return reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    const unsigned count = (unsigned)reader.integer(1);
    if (!reader.good() || !count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count > FVM_FILTER_GRADIENT_STOPS)
    {
        return FVM_UNSUPPORTED;
    }
    filter.stops.resize(count);
    for (unsigned index = 0; index < count; ++index)
    {
        filter.stops[index].color = rgba(reader);
    }
    for (unsigned index = 0; index < count; ++index)
    {
        filter.stops[index].ratio = (unsigned)reader.integer(1);
        if (index && filter.stops[index].ratio < filter.stops[index - 1].ratio)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Read one blur, shadow, glow or bevel record and its optional gradient.
 * RU: Прочитать размытие, тень, свечение или фаску с возможным градиентом. */
FVM_Result shade(FVM_SWFReader &reader, FVM_DisplayFilter &filter)
{
    const bool blur = filter.kind == FVM_FILTER_BLUR;
    const bool gradient = filter.kind == FVM_FILTER_GRADIENT_GLOW || filter.kind == FVM_FILTER_GRADIENT_BEVEL;
    const bool extended = gradient || filter.kind == FVM_FILTER_BEVEL;
    if (!blur)
    {
        FVM_Result result = colors(reader, filter, gradient);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const double x = fixed(reader);
    const double y = fixed(reader);
    filter.blur_x = x < 0 ? 0 : x > FVM_FILTER_MAX_BLUR ? FVM_FILTER_MAX_BLUR : x;
    filter.blur_y = y < 0 ? 0 : y > FVM_FILTER_MAX_BLUR ? FVM_FILTER_MAX_BLUR : y;
    if (blur)
    {
        const unsigned flags = (unsigned)reader.integer(1);
        filter.passes = flags >> FVM_SWF_BLUR_PASS_SHIFT;
        return reader.good() && !(flags & FVM_SWF_BLUR_RESERVED) ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (filter.kind != FVM_FILTER_GLOW)
    {
        filter.angle = fixed(reader);
        filter.distance = fixed(reader);
    }
    filter.strength = reader.integer(2) / FVM_SWF_FILTER_STRENGTH_SCALE;
    const unsigned flags = (unsigned)reader.integer(1);
    filter.inner = (flags & FVM_SWF_FILTER_INNER) != 0;
    filter.knockout = (flags & FVM_SWF_FILTER_KNOCKOUT) != 0;
    filter.composite = (flags & FVM_SWF_FILTER_COMPOSITE) != 0;
    filter.on_top = extended && (flags & FVM_SWF_FILTER_ON_TOP);
    filter.passes = flags & (extended ? FVM_SWF_FILTER_PASSES4 : FVM_SWF_FILTER_PASSES5);
    return reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
}
}


/* EN/RU: See display_filters.hpp. / См. display_filters.hpp. */
FVM_Result fvm_swf_read_filters(FVM_SWFReader &reader, fvm_detail::vector<FVM_DisplayFilter> &out)
{
    const unsigned count = (unsigned)reader.integer(1);
    if (!reader.good())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count > FVM_FILTER_MAX_COUNT)
    {
        return FVM_UNSUPPORTED;
    }
    out.resize(count);
    for (unsigned index = 0; index < count; ++index)
    {
        FVM_DisplayFilter &filter = out[index];
        filter.kind = (unsigned)reader.integer(1);
        if (!reader.good() || filter.kind > FVM_FILTER_GRADIENT_BEVEL)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Result result;
        if (filter.kind == FVM_FILTER_COLOR_MATRIX)
        {
            result = coefficients(reader, FVM_FILTER_MATRIX_VALUES, filter.matrix) ? FVM_OK : FVM_INVALID_ARGUMENT;
        }
        else if (filter.kind == FVM_FILTER_CONVOLUTION)
        {
            result = convolution(reader, filter);
        }
        else
        {
            result = shade(reader, filter);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
