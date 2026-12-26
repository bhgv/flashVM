/* Copyright (c) 2026 bhgv
 * EN: Validate AS3 gradient arguments and publish shared retained paint.
 * RU: Проверять аргументы градиента AS3 и сохранять стиль в общем контуре.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "graphics.hpp"
#include "graphics_gradient.hpp"
#include "host_bindings.hpp"
#include "matrix.hpp"
#include "../standard/gradient.hpp"
#include "../standard/gradient_constants.h"
#include "../standard/movieclip_constants.h"
#include "../standard/movieclip_storage.hpp"
#include <cmath>
#include <cfloat>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: One public gradient class constant and its string value.
 * RU: Одна открытая константа класса градиента и её строковое значение. */
struct Option
{
    GlobalNative owner; /* Declaring class token. */
    const char *name;   /* Exact field name. */
    const char *value;  /* Exact AS3 string spelling. */
};

const Option Options[] = {{NativeGradientType, "LINEAR", "linear"}, {NativeGradientType, "RADIAL", "radial"},
    {NativeSpreadMethod, "PAD", "pad"}, {NativeSpreadMethod, "REFLECT", "reflect"},
    {NativeSpreadMethod, "REPEAT", "repeat"}, {NativeInterpolationMethod, "RGB", "rgb"},
    {NativeInterpolationMethod, "LINEAR_RGB", "linearRGB"}}; /* Flash 9 option constants. */


/* EN: Materialize one argument failure without changing the saved paint.
 * RU: Выдать ошибку аргумента, сохранив предыдущий стиль. */
FVM_Result invalid(FVM_Context *context, const char *message)
{
    return raise_error(context, NativeArgumentError, message, FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
}


/* EN: Translate validation into existing AS3 errors only at script entry.
 * RU: Преобразовать проверку в существующие ошибки AS3 только на входе скрипта. */
FVM_Result gradient_error(FVM_Context *context, GradientProblem error)
{
    switch (error)
    {
    case GradientValid:
        return FVM_OK;
    case GradientInvalidKind:
        return invalid(context, "Invalid gradient type");
    case GradientInvalidSpread:
        return invalid(context, "Invalid gradient spread");
    case GradientInvalidInterpolation:
        return invalid(context, "Invalid gradient interpolation");
    case GradientWrongMatrix:
        return raise_error(context, NativeTypeError, "Gradient requires a Matrix", FVM_AVM2_COERCION_ERROR);
    case GradientInvalidMatrix:
        return invalid(context, "Invalid gradient matrix");
    case GradientInvalidStop:
        return invalid(context, "Invalid gradient stop position or opacity");
    case GradientUnorderedStop:
        return invalid(context, "Gradient stop positions must be ordered");
    }
    return FVM_INVALID_ARGUMENT;
}
}


/* EN/RU: See graphics_gradient.hpp. / См. graphics_gradient.hpp. */
GradientProblem configure_graphics_gradient(FVM_Context *context, const FVM_Value &type, const FVM_Value &matrix,
                     const FVM_Value &spread, const FVM_Value &interpolation, FVM_ClipGradient &style)
{
    if (!core_name(type, "linear") && !core_name(type, "radial"))
    {
        return GradientInvalidKind;
    }
    style.type = core_name(type, "radial") ? FVM_GRADIENT_RADIAL : FVM_GRADIENT_LINEAR;
    style.spread = FVM_GRADIENT_SPREAD_PAD;
    if (core_name(spread, "reflect"))
    {
        style.spread = FVM_GRADIENT_SPREAD_REFLECT;
    }
    else if (core_name(spread, "repeat"))
    {
        style.spread = FVM_GRADIENT_SPREAD_REPEAT;
    }
    else if (!core_name(spread, "pad"))
    {
        return GradientInvalidSpread;
    }
    if (!core_name(interpolation, "rgb") && !core_name(interpolation, "linearRGB"))
    {
        return GradientInvalidInterpolation;
    }
    style.interpolation = core_name(interpolation, "linearRGB") ? FVM_GRADIENT_INTERPOLATION_LINEAR_RGB :
        FVM_GRADIENT_INTERPOLATION_RGB;
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    FVM_Object *explicit_matrix = matrix_value(context, matrix);
    if (!explicit_matrix && matrix.type != FVM_VALUE_NULL && matrix.type != FVM_VALUE_UNDEFINED)
    {
        return GradientWrongMatrix;
    }
    style.matrix = explicit_matrix ? matrix_snapshot(*explicit_matrix) : identity;
    const FVM_Affine &m = style.matrix;
    const double limit = FVM_MOVIECLIP_MAX_DRAW_COORDINATE;
    if (!(std::fabs(m.xx) <= limit && std::fabs(m.xy) <= limit && std::fabs(m.yx) <= limit &&
          std::fabs(m.yy) <= limit && std::fabs(m.x0) <= limit && std::fabs(m.y0) <= limit &&
          fvm_movieclip_gradient_matrix_valid(m)))
    {
        return GradientInvalidMatrix;
    }
    return GradientValid;
}


/* EN/RU: See graphics_gradient.hpp. / См. graphics_gradient.hpp. */
GradientProblem pack_graphics_gradient_stop(unsigned long color, double alpha, double ratio,
    const FVM_GradientStop *previous, FVM_GradientStop &out)
{
    const double maximum = FVM_MOVIECLIP_GRADIENT_MAX_RATIO;
    if (!(ratio >= 0 && ratio <= maximum && std::fabs(alpha) <= DBL_MAX))
    {
        return GradientInvalidStop;
    }
    const double position = std::floor(ratio) / maximum;
    if (previous && position < previous->ratio)
    {
        return GradientUnorderedStop;
    }
    out.ratio = position;
    out.color.r = static_cast<unsigned char>(color >> 16);
    out.color.g = static_cast<unsigned char>(color >> 8);
    out.color.b = static_cast<unsigned char>(color);
    out.color.a = static_cast<unsigned char>(std::floor((alpha < 0 ? 0 : alpha > 1 ? 1 : alpha) * maximum + 0.5));
    return GradientValid;
}


/* EN/RU: See graphics_gradient.hpp. / См. graphics_gradient.hpp. */
bool gradient_option_class(GlobalNative id)
{
    return id == NativeGradientType || id == NativeSpreadMethod || id == NativeInterpolationMethod;
}


/* EN/RU: See graphics_gradient.hpp. / См. graphics_gradient.hpp. */
FVM_Result read_gradient_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out)
{
    for (size_t i = 0; i < sizeof(Options) / sizeof(*Options); ++i)
    {
        if (id == Options[i].owner && core_name(key, Options[i].name))
        {
            return fvm_value_string(&out, Options[i].value);
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result GraphicsOperation::gradient(FVM_Object &clip, bool stroke, size_t count,
                                       const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    fvm_detail::vector<FVM_Value> options(3);
    FVM_ValueVectorRootScope roots(context, options);
    options[0] = args[0];
    fvm_value_string(&options[1], "pad");
    fvm_value_string(&options[2], "rgb");
    if (count > 5)
    {
        options[1] = args[5];
    }
    if (count > 6)
    {
        options[2] = args[6];
    }
    for (size_t i = 0; i < options.size(); ++i)
    {
        const FVM_Result status = frame_.coerce_operand(options[i], StringType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Value matrix = count > 4 ? args[4] : fvm_movieclip_storage::object(0);
    FVM_ClipGradient style = FVM_ClipGradient();
    FVM_Result status = gradient_error(context, configure_graphics_gradient(context, options[0], matrix,
        options[1], options[2], style));
    if (status != FVM_OK)
    {
        return status;
    }
    if (count > 7 && style.type == FVM_GRADIENT_RADIAL)
    {
        FVM_Value focal = args[7];
        status = frame_.coerce_operand(focal, NumberType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!(std::fabs(focal.number) < FVM_GRADIENT_FOCAL_LIMIT))
        {
            return invalid(context, "Gradient focal ratio is outside the open interval (-1, 1)");
        }
        style.focal = focal.number;
    }
    FVM_GradientStop stops[FVM_GRADIENT_MAX_STOPS];
    status = gradient_stops(args + 1, stops, style.count);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object *data = 0;
    status = state(&clip, data);
    if (status == FVM_OK)
    {
        FVM_Value line;
        fvm_value_undefined(&out);
        if (!stroke || (field(data, "stroke", line) == FVM_OK && line.type == FVM_VALUE_NUMBER && line.number != 0))
        {
            style.stops = stops;
            status = fvm_movieclip_publish_gradient(*data, style, stroke);
        }
    }
    return status;
}


/* [GC:] EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result GraphicsOperation::gradient_stops(const FVM_Value *arrays, FVM_GradientStop *stops, unsigned int &count)
{
    FVM_Context *context = frame_.script_.context;
    unsigned long lengths[3];
    for (size_t i = 0; i < 3; ++i)
    {
        if (!array_receiver(context, arrays[i]))
        {
            return raise_error(context, NativeTypeError, "Gradient stops require Arrays", FVM_AVM2_COERCION_ERROR);
        }
        const FVM_Result status = frame_.array_scan_length(arrays[i], lengths[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (!lengths[0] || lengths[0] > FVM_GRADIENT_MAX_STOPS || lengths[0] != lengths[1] || lengths[0] != lengths[2])
    {
        return invalid(context, "Gradient stop arrays must have the same valid length");
    }
    for (unsigned int i = 0; i < lengths[0]; ++i)
    {
        double values[3];
        for (size_t component = 0; component < 3; ++component)
        {
            FVM_Value element;
            FVM_Result status = frame_.array_scan_element(arrays[component], i, element);
            if (status == FVM_OK)
            {
                status = frame_.coerce_operand(element, component == 0 ? UIntType : NumberType, FVM_AVM2_NO_CLASS);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            values[component] = element.number;
        }
        const GradientProblem problem = pack_graphics_gradient_stop(static_cast<unsigned long>(values[0]),
            values[1], values[2], i ? stops + i - 1 : 0, stops[i]);
        if (problem != GradientValid)
        {
            return gradient_error(context, problem);
        }
    }
    count = static_cast<unsigned int>(lengths[0]);
    return FVM_OK;
}
}
