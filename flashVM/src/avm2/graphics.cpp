/* Copyright (c) 2026 bhgv
 * EN: Apply standard AS3 drawing commands through FlashVM's retained paths.
 * RU: Выполнять стандартные команды рисования AS3 через сохраняемые контуры FlashVM.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "bitmap.hpp"
#include "core_members.hpp"
#include "graphics.hpp"
#include "matrix.hpp"
#include "../standard/bitmap_fill.hpp"
#include "../standard/movieclip_storage.hpp"
#include "vector_value.hpp"
#include "flashvm/graphics_path.h"
#include "flashvm/graphics_mesh.h"
#include "flashvm/graphics_data.h"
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
    unsigned int swf_version; /* EN: Minimum container. / RU: Минимальная версия. */
};

const PenMethod Methods[] = {
    {"clear", 0, 0, false, 9}, {"beginFill", 1, 2, false, 9}, {"endFill", 0, 0, false, 9},
    {"lineStyle", 0, 8, false, 9}, {"moveTo", 2, 2, false, 9}, {"lineTo", 2, 2, false, 9},
    {"curveTo", 4, 4, false, 9}, {"drawRect", 4, 4, true, 9}, {"drawCircle", 3, 3, true, 9},
    {"drawEllipse", 4, 4, true, 9}, {"drawRoundRect", 5, 6, true, 9}, {"drawRoundRectComplex", 8, 8, true, 9},
    {"beginGradientFill", 4, 8, false, 9}, {"lineGradientStyle", 4, 8, false, 9}, {"beginBitmapFill", 1, 4, false, 9},
    {"beginShaderFill", 1, 2, false, 10}, {"lineShaderStyle", 1, 2, false, 10},
    {"lineBitmapStyle", 1, 4, false, 10}, {"drawPath", 2, 3, false, 10}, {"drawTriangles", 1, 4, false, 10}, {"drawGraphicsData", 1, 1, false, 10}, {"cubicCurveTo", 6, 6, false, 13}
}; /* EN: Version-gated pen methods. / RU: Методы пера с версионным допуском. */


/* EN: Find an exact method by its counted key.
 * RU: Найти метод по точному ключу с известной длиной. */
const PenMethod *find(const FVM_Value &key, unsigned int version)
{
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (version >= Methods[i].swf_version && core_name(key, Methods[i].name))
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
size_t graphics_arity(const FVM_Value &key, unsigned int version)
{
    const PenMethod *method = find(key, version);
    return method ? method->maximum : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result GraphicsOperation::method(FVM_Object &clip, const FVM_Value &key,
                                     size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const PenMethod *method = find(key, frame_.script_.movie.swf_version);
    if (!method)
    {
        if (find(key, static_cast<unsigned int>(-1)))
        {
            return raise_error(context, NativeReferenceError, "Graphics member requires a newer SWF",
                FVM_AVM2_SEALED_READ_ERROR);
        }
        return FVM_NOT_FOUND;
    }
    if (count < method->minimum || count > method->maximum)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Graphics arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (core_name(key, "drawPath"))
    {
        return draw_path(clip, count, args, out);
    }
    if (core_name(key, "drawTriangles"))
    {
        return draw_triangles(clip, count, args, out);
    }
    if (core_name(key, "drawGraphicsData"))
    {
        if (args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED)
        {
            return raise_error(context, NativeTypeError, "Graphics data requires a non-null vector",
                FVM_AVM2_DISPLAY_NULL_ARGUMENT);
        }
        const VectorValue *vector = vector_value(context, args[0]);
        if (!vector || vector->type != VectorGraphicsDataType)
        {
            return raise_error(context, NativeTypeError, "Graphics data requires Vector.<IGraphicsData>",
                FVM_AVM2_COERCION_ERROR);
        }
        const FVM_Result result = fvm_graphics_clip_draw_data(context, &clip, args[0].object,
            frame_.script_.movie.swf_version);
        if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
        {
            return raise_error(context, NativeArgumentError, "Invalid or unsupported Graphics data",
                FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
        }
        if (result == FVM_OK)
        {
            fvm_value_undefined(&out);
        }
        return result;
    }
    if (core_name(key, "beginShaderFill") || core_name(key, "lineShaderStyle"))
    {
        return shader(clip, core_name(key, "lineShaderStyle"), count, args, out);
    }
    const bool gradient_stroke = core_name(key, "lineGradientStyle");
    if (gradient_stroke || core_name(key, "beginGradientFill"))
    {
        return gradient(clip, gradient_stroke, count, args, out);
    }
    const bool bitmap_stroke = core_name(key, "lineBitmapStyle");
    if (bitmap_stroke || core_name(key, "beginBitmapFill"))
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
        if (bitmap_stroke)
        {
            /* [GC:] EN: Direct AS3 bitmap stroke uses the same raw style
             * publisher as GraphicsStroke, after typed argument conversion.
             * RU: AS3 bitmap-обводка использует тот же издатель стиля, что
             * GraphicsStroke, после типизированного приведения аргументов. */
            FVM_Object *data = 0;
            FVM_Result result = fvm_movieclip_storage::state(&clip, data);
            FVM_Affine matrix = {1, 0, 0, 1, 0, 0};
            if (result == FVM_OK && count > 1 && values[1].type != FVM_VALUE_NULL)
            {
                const FVM_Object *value = matrix_value(context, values[1]);
                if (!value)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                matrix = matrix_snapshot(*value);
            }
            FVM_Value line;
            if (result == FVM_OK && fvm_movieclip_storage::field(data, "stroke", line) == FVM_OK &&
                line.type == FVM_VALUE_NUMBER && line.number != 0)
            {
                result = fvm_movieclip_bitmap_style(context, data,
                    values[0].type == FVM_VALUE_OBJECT ? values[0].object : 0, matrix,
                    count <= 2 || values[2].boolean != 0,
                    count > 3 && values[3].boolean != 0, true);
            }
            if (result == FVM_INVALID_ARGUMENT)
            {
                return raise_error(context, NativeArgumentError, "Invalid bitmap stroke",
                    FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
            }
            if (result == FVM_OK)
            {
                fvm_value_undefined(&out);
            }
            return result;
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


/* [GC:] EN: Snapshot typed arrays after winding coercion. No script runs
 * while reading dense vectors or publishing the validated native path.
 * RU: Скопировать типизированные массивы после приведения правила заливки.
 * При чтении плотных векторов и публикации пути скрипт не выполняется. */
FVM_Result GraphicsOperation::draw_path(FVM_Object &clip, size_t count,
                                        const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    unsigned int winding = FVM_GRAPHICS_PATH_EVEN_ODD;
    if (count > 2)
    {
        fvm_detail::vector<FVM_Value> selected(1);
        FVM_ValueVectorRootScope roots(script.context, selected);
        selected[0] = args[2];
        FVM_Result result = frame_.coerce_operand(selected[0], StringType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        if (core_name(selected[0], "nonZero"))
        {
            winding = FVM_GRAPHICS_PATH_NONZERO;
        }
        else if (!core_name(selected[0], "evenOdd"))
        {
            return raise_error(script.context, NativeArgumentError, "Invalid GraphicsPath winding",
                FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
        }
    }
    const VectorValue *commands = vector_value(script.context, args[0]);
    const VectorValue *data = vector_value(script.context, args[1]);
    if (args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED ||
        args[1].type == FVM_VALUE_NULL || args[1].type == FVM_VALUE_UNDEFINED)
    {
        return raise_error(script.context, NativeTypeError, "GraphicsPath requires non-null vectors",
            FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }
    if (!commands || commands->type != VectorIntType || !data || data->type != VectorNumberType)
    {
        return raise_error(script.context, NativeTypeError, "GraphicsPath requires Vector.<int> and Vector.<Number>",
            FVM_AVM2_COERCION_ERROR);
    }
    if (commands->elements.size() > FVM_GRAPHICS_PATH_MAX_COMMANDS ||
        data->elements.size() > FVM_GRAPHICS_PATH_MAX_COORDINATES)
    {
        return raise_error(script.context, NativeArgumentError, "GraphicsPath exceeds bounded input",
            FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
    }
    fvm_detail::vector<long> selectors(commands->elements.size());
    fvm_detail::vector<double> coordinates(data->elements.size());
    for (size_t i = 0; i < selectors.size(); ++i)
    {
        FVM_Result result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        selectors[i] = static_cast<long>(commands->elements[i].number);
    }
    for (size_t i = 0; i < coordinates.size(); ++i)
    {
        FVM_Result result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        coordinates[i] = data->elements[i].number;
    }
    const FVM_Result result = fvm_graphics_clip_draw_path(script.context, &clip,
        selectors.begin(), selectors.size(), coordinates.begin(), coordinates.size(),
        winding, script.movie.swf_version);
    if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
    {
        return raise_error(script.context, NativeArgumentError, "Invalid or unsupported GraphicsPath command data",
            FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
    }
    if (result == FVM_OK)
    {
        fvm_value_undefined(&out);
    }
    return result;
}
/* [GC:] EN: Coerce culling before borrowing dense typed vectors, then copy
 * each value under the same execution-work budget as drawPath.
 * RU: Привести culling до заимствования плотных векторов; копировать каждое
 * значение с тем же лимитом вычислений, что и drawPath. */
FVM_Result GraphicsOperation::draw_triangles(FVM_Object &clip, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    unsigned int culling = FVM_GRAPHICS_MESH_CULL_NONE;
    if (count > 3)
    {
        fvm_detail::vector<FVM_Value> selected(1);
        FVM_ValueVectorRootScope roots(script.context, selected);
        selected[0] = args[3];
        const FVM_Result result = frame_.coerce_operand(selected[0], StringType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        if (core_name(selected[0], "positive"))
        {
            culling = FVM_GRAPHICS_MESH_CULL_POSITIVE;
        }
        else if (core_name(selected[0], "negative"))
        {
            culling = FVM_GRAPHICS_MESH_CULL_NEGATIVE;
        }
        else if (!core_name(selected[0], "none"))
        {
            return raise_error(script.context, NativeArgumentError, "Invalid triangle culling",
                FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
        }
    }
    if (args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED)
    {
        return raise_error(script.context, NativeTypeError, "Graphics triangles require vertices",
            FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }
    const bool indexed = count > 1 && args[1].type != FVM_VALUE_NULL && args[1].type != FVM_VALUE_UNDEFINED;
    const bool textured = count > 2 && args[2].type != FVM_VALUE_NULL && args[2].type != FVM_VALUE_UNDEFINED;
    const VectorValue *vertices = vector_value(script.context, args[0]);
    const VectorValue *indices = indexed ? vector_value(script.context, args[1]) : 0;
    const VectorValue *uvt = textured ? vector_value(script.context, args[2]) : 0;
    if (!vertices || vertices->type != VectorNumberType ||
        (indexed && (!indices || indices->type != VectorIntType)) ||
        (textured && (!uvt || uvt->type != VectorNumberType)))
    {
        return raise_error(script.context, NativeTypeError,
            "Graphics triangles require Number, int and Number vectors", FVM_AVM2_COERCION_ERROR);
    }
    const size_t coordinate_count = vertices->elements.size();
    const size_t index_count = indices ? indices->elements.size() : 0;
    const size_t uvt_count = uvt ? uvt->elements.size() : 0;
    if (coordinate_count > 2 * FVM_GRAPHICS_MESH_MAX_VERTICES ||
        index_count > 3 * FVM_GRAPHICS_MESH_MAX_TRIANGLES ||
        uvt_count > 3 * FVM_GRAPHICS_MESH_MAX_VERTICES)
    {
        return raise_error(script.context, NativeArgumentError, "Graphics triangles exceed bounded input",
            FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
    }
    fvm_detail::vector<double> xy(coordinate_count), texture(uvt_count);
    fvm_detail::vector<long> corners(index_count);
    for (size_t i = 0; i < coordinate_count; ++i)
    {
        const FVM_Result result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        xy[i] = vertices->elements[i].number;
    }
    for (size_t i = 0; i < index_count; ++i)
    {
        const FVM_Result result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        corners[i] = static_cast<long>(indices->elements[i].number);
    }
    for (size_t i = 0; i < uvt_count; ++i)
    {
        const FVM_Result result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        texture[i] = uvt->elements[i].number;
    }
    /* EN: Null indices differ from a supplied empty Vector.
     * RU: Null indices отличается от переданного пустого Vector. */
    const long empty_index = 0;
    const double empty_uv = 0;
    const FVM_Result result = fvm_graphics_clip_draw_triangles(script.context, &clip,
        xy.begin(), xy.size(), indexed ? (index_count ? corners.begin() : &empty_index) : 0,
        index_count, textured ? (uvt_count ? texture.begin() : &empty_uv) : 0,
        uvt_count, culling, script.movie.swf_version);
    if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
    {
        return raise_error(script.context, NativeArgumentError, "Invalid or unsupported Graphics triangles",
            FVM_AVM2_GRAPHICS_COORDINATE_ERROR);
    }
    if (result == FVM_OK)
    {
        fvm_value_undefined(&out);
    }
    return result;
}
}
