/* Copyright (c) 2026 bhgv
 * EN: Apply standard AS3 drawing commands through FlashVM's retained paths.
 * RU: Выполнять стандартные команды рисования AS3 через сохраняемые контуры FlashVM.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "bitmap.hpp"
#include "core_members.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_constants.h"
#include <new>
#include <cmath>

namespace fvm_avm2
{
namespace
{


/* EN: Describe a pen method's argument range and dispatch.
 * RU: Описать диапазон параметров и вызов метода пера. */
struct PenMethod
{
    const char *name;        /* Public AS3 and legacy name. */
    unsigned int minimum;  /* Required argument count. */
    unsigned int maximum;  /* Formal argument count. */
    bool composite;        /* Emits a native path with several commands. */
};

const PenMethod Methods[] = {
    {"clear", 0, 0, false}, {"beginFill", 1, 2, false}, {"endFill", 0, 0, false},
    {"lineStyle", 0, 8, false}, {"moveTo", 2, 2, false}, {"lineTo", 2, 2, false},
    {"curveTo", 4, 4, false}, {"drawRect", 4, 4, true}, {"drawCircle", 3, 3, true},
    {"drawEllipse", 4, 4, true}, {"drawRoundRect", 5, 6, true}, {"drawRoundRectComplex", 8, 8, true},
    {"beginGradientFill", 4, 8, false}, {"lineGradientStyle", 4, 8, false}, {"beginBitmapFill", 1, 4, false}
}; /* Flash 9 paint and path-building methods. */


/* EN: Find an exact method by its counted key.
 * RU: Найти метод по точному ключу с известной длиной. */
const PenMethod *find(const FVM_Value &key)
{
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (core_name(key, Methods[i].name))
        {
            return Methods + i;
        }
    }
    return 0;
}


/* EN: Reject coordinates the shared drawing storage cannot represent.
 * RU: Отклонить координаты за пределами общего хранилища контуров. */
bool coordinate(double value)
{
    return std::fabs(value) <= FVM_MOVIECLIP_MAX_DRAW_COORDINATE;
}
}


/* [GC:] EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result call_native_pen(FVM_Object &clip, const char *name, unsigned int count, const FVM_Value *args, FVM_Value &out)
{
    if (!clip.prototype)
    {
        return FVM_NOT_FOUND;
    }
    try
    {
        const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator method =
            clip.prototype->methods.find(name);
        if (method == clip.prototype->methods.end() || !method->second.callback)
        {
            return FVM_NOT_FOUND;
        }
        FVM_NativeCallGuard guard(clip.owner);
        return method->second.callback(clip.owner, &clip, count, args, &out, method->second.userdata);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See graphics.hpp. / См. graphics.hpp. */
size_t graphics_arity(const FVM_Value &key)
{
    const PenMethod *method = find(key);
    return method ? method->maximum : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result GraphicsOperation::method(FVM_Object &clip, const FVM_Value &key,
                                     size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const PenMethod *method = find(key);
    if (!method)
    {
        return FVM_NOT_FOUND;
    }
    if (count < method->minimum || count > method->maximum)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Graphics arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool gradient_stroke = core_name(key, "lineGradientStyle");
    if (gradient_stroke || core_name(key, "beginGradientFill"))
    {
        return gradient(clip, gradient_stroke, count, args, out);
    }
    if (core_name(key, "beginBitmapFill"))
    {
        fvm_detail::vector<FVM_Value> values(count);
        FVM_ValueVectorRootScope roots(context, values);
        const Type fields[] = {BitmapDataType, MatrixType, BooleanType, BooleanType};
        for (size_t i = 0; i < count; ++i)
        {
            values[i] = args[i];
            const FVM_Result result = frame_.coerce_operand(values[i], fields[i], FVM_AVM2_NO_CLASS);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const FVM_Result result = count > 1 ? bitmap_matrix(context, values[1]) : FVM_OK;
        return result == FVM_OK ? call_native_pen(clip, method->name, static_cast<unsigned int>(count),
            values.begin(), out) : result;
    }
    const bool fill = core_name(key, "beginFill");
    const bool stroke = core_name(key, "lineStyle");
    const bool paint = fill || stroke;
    const size_t color = fill ? 0 : 1;
    const size_t alpha = fill ? 1 : 2;
    const bool round_rect = core_name(key, "drawRoundRect");
    fvm_detail::vector<FVM_Value> values(method->maximum);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const Type type = stroke && i == 3 ? BooleanType :
            stroke && i >= 4 && i <= 6 ? StringType : paint && i == color ? UIntType : NumberType;
        const FVM_Result status = frame_.coerce_operand(values[i], type, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        if (stroke && i >= 4 && i <= 6 && values[i].type == FVM_VALUE_NULL)
        {
            fvm_value_undefined(&values[i]);
        }
        if (!paint && !(round_rect && i == 5 && values[i].number != values[i].number) &&
            !coordinate(values[i].number))
        {
            return raise_error(context, NativeArgumentError, "Invalid Graphics coordinate", FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
        }
    }
    if (paint && count > alpha)
    {
        const double opacity = values[alpha].number;
        fvm_value_number(&values[alpha], opacity == opacity ? opacity * FVM_AVM2_DISPLAY_PERCENT : 0);
    }
    if (stroke && count && values[0].number != values[0].number)
    {
        fvm_value_undefined(&values[0]);
    }
    if (method->composite)
    {
        if (round_rect && (count < 6 || values[5].number != values[5].number))
        {
            values[5] = values[4];
        }
        const FVM_Result status = draw_graphics_shape(clip, key, values.begin(), out);
        return status == FVM_INVALID_ARGUMENT ?
            raise_error(context, NativeArgumentError, "Invalid Graphics shape", FVM_AVM2_GRAPHICS_COORDINATE_ERROR) : status;
    }
    return call_native_pen(clip, method->name, static_cast<unsigned int>(count), values.begin(), out);
}
}
