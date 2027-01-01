/* Copyright (c) 2026 bhgv
 * EN: Construct, compose and update the affine coefficients of flash.geom.Matrix.
 * RU: Создавать, составлять и изменять коэффициенты flash.geom.Matrix.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "bitmap.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "matrix.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/gradient_constants.h"
#include "../standard/movieclip_storage.hpp"
#include <cmath>
#include <limits>

namespace fvm_avm2
{
namespace
{
const FVM_Affine Identity = {1, 0, 0, 1, 0, 0}; /* AS3 constructor and identity defaults. */


/* EN: Bind each public field to its affine coefficient and private slot.
 * RU: Сопоставить открытое поле коэффициенту и закрытому слоту. */
struct Coefficient
{
    const char *name;            /* Public AS3 identifier. */
    double FVM_Affine::*member;  /* Corresponding component of FVM_Affine. */
};

const Coefficient Fields[] = {{"a", &FVM_Affine::xx}, {"b", &FVM_Affine::yx}, {"c", &FVM_Affine::xy},
    {"d", &FVM_Affine::yy}, {"tx", &FVM_Affine::x0}, {"ty", &FVM_Affine::y0}}; /* Slot order. */
const size_t FieldCount = sizeof(Fields) / sizeof(*Fields); /* Number of affine components. */


/* EN: Describe a Matrix operation and its positional arity.
 * RU: Описать операцию матрицы и число позиционных аргументов. */
struct MatrixMethod
{
    const char *name;   /* Public AS3 identifier. */
    size_t minimum;    /* Required positional args. */
    size_t maximum;    /* Full signature length. */
};

const MatrixMethod Methods[] = {{"clone", 0, 0}, {"identity", 0, 0}, {"concat", 1, 1}, {"rotate", 1, 1},
    {"scale", 2, 2}, {"translate", 2, 2}, {"createBox", 2, 5},
    {"createGradientBox", 2, 5}, {"transformPoint", 1, 1}, {"deltaTransformPoint", 1, 1},
    {"invert", 0, 0}, {"toString", 0, 0}}; /* Player 9 affine operations. */


/* EN: Find the coefficient with this exact public key.
 * RU: Найти коэффициент по точному открытому ключу. */
size_t field_index(const FVM_Value &key)
{
    for (size_t i = 0; i < FieldCount; ++i)
    {
        if (core_name(key, Fields[i].name))
        {
            return i;
        }
    }
    return FieldCount;
}


/* EN: Find the exact method signature for key.
 * RU: Найти точную сигнатуру метода по ключу. */
const MatrixMethod *find_method(const FVM_Value &key)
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


/* EN: Store numeric coefficients in the matrix's private slots.
 * RU: Записать числовые коэффициенты в закрытые слоты. */
void assign(FVM_Object &target, const FVM_Affine &values)
{
    for (size_t i = 0; i < FieldCount; ++i)
    {
        fvm_value_number(&target.indexed[static_cast<unsigned long>(i)], values.*Fields[i].member);
    }
}


/* [GC:] EN: Dispatch shared geometry on a temporary native matrix and commit a successful inverse.
 * RU: Выполнить общую геометрическую операцию на временной матрице и сохранить успешное обращение. */
FVM_Result native_geometry(FVM_Object &matrix, const char *name, size_t count, const FVM_Value *args,
                           bool invert, FVM_Value &out)
{
    FVM_Context *context = matrix.owner;
    if (count && bitmap_value_type(context, args[0]) != PointType)
    {
        const bool null_point = args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED;
        return raise_error(context, NativeTypeError, "Matrix requires a Point",
            null_point ? FVM_AVM2_NULL_PROPERTY_ERROR : FVM_AVM2_COERCION_ERROR);
    }
    FVM_Value adapted = fvm_movieclip_storage::object(&matrix);
    FVM_Result result = bitmap_matrix(context, adapted);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, adapted.object);
    result = fvm_object_call(context, adapted.object, name, static_cast<unsigned int>(count), args, &out);
    if (result == FVM_OK && invert)
    {
        FVM_Affine values;
        for (size_t i = 0; i < FieldCount; ++i)
        {
            FVM_Value value;
            result = fvm_object_get(context, adapted.object, Fields[i].name, &value);
            if (result != FVM_OK || value.type != FVM_VALUE_NUMBER)
            {
                return result == FVM_OK ? FVM_ERROR : result;
            }
            values.*Fields[i].member = value.number;
        }
        assign(matrix, values);
    }
    return result;
}


/* EN: Build a box using scale and rotation radians, or map the full gradient span to its size.
 * RU: Построить матрицу по масштабу и повороту либо отобразить диапазон градиента на размеры. */
FVM_Affine box(const double *args, bool gradient)
{
    const double factor = gradient ? FVM_MOVIECLIP_GRADIENT_DIAMETER : 1;
    const double x = args[0] / factor, y = args[1] / factor;
    const double cosine = std::cos(args[2]), sine = std::sin(args[2]);
    const FVM_Affine result = {cosine * x, sine * y, -sine * x, cosine * y,
        args[3] + (gradient ? args[0] / 2 : 0), args[4] + (gradient ? args[1] / 2 : 0)};
    return result;
}
}


/* EN: Apply second after first, including its effect on translation.
 * RU: Применить вторую матрицу после первой с учётом переноса. */
FVM_Affine matrix_concatenate(const FVM_Affine &first, const FVM_Affine &second)
{
    FVM_Affine result = {first.xx * second.xx, 0, 0, first.yy * second.yy,
        first.x0 * second.xx + second.x0, first.y0 * second.yy + second.y0};
    if (first.yx != 0 || first.xy != 0 || second.yx != 0 || second.xy != 0)
    {
        result.xx += first.yx * second.xy;
        result.yy += first.xy * second.yx;
        result.yx = first.xx * second.yx + first.yx * second.yy;
        result.xy = first.xy * second.xx + first.yy * second.xy;
        result.x0 += first.y0 * second.xy;
        result.y0 += first.x0 * second.yx;
    }
    return result;
}


/* EN/RU: Contract/Договор — matrix.hpp. */
const char *matrix_field_name(size_t slot)
{
    return slot < FieldCount ? Fields[slot].name : 0;
}


/* [GC:] EN: Allocate and initialize a local Matrix before publishing it.
 * RU: Создать и заполнить матрицу текущего контекста до выдачи результата. */
FVM_Result new_matrix_value(FVM_Context *context, const FVM_Affine &values, FVM_Value &out)
{
    FVM_Object *matrix = 0;
    const FVM_Result status = fvm_object_create(context, &matrix);
    if (status == FVM_OK)
    {
        FVM_ObjectRootScope root(context, matrix);
        matrix->resource_kind = FVM_RESOURCE_AVM2_MATRIX;
        assign(*matrix, values);
        out = fvm_movieclip_storage::object(matrix);
    }
    return status;
}


/* EN/RU: See matrix.hpp. / См. matrix.hpp. */
FVM_Object *matrix_value(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *matrix = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    return matrix && matrix->owner == context && matrix->resource_kind == FVM_RESOURCE_AVM2_MATRIX ? matrix : 0;
}


/* EN: Read a slot as a Number even if a host has removed or replaced it.
 * RU: Прочитать числовой слот, учитывая удаление или замену через API хоста. */
static double coefficient(const FVM_Object &matrix, unsigned long index)
{
    const fvm_movieclip_storage::Slots::const_iterator slot = matrix.indexed.find(index);
    return slot != matrix.indexed.end() && slot->second.type == FVM_VALUE_NUMBER ?
        slot->second.number : std::numeric_limits<double>::quiet_NaN();
}


/* EN/RU: See matrix.hpp. / См. matrix.hpp. */
FVM_Affine matrix_snapshot(const FVM_Object &matrix)
{
    FVM_Affine snapshot;
    for (size_t i = 0; i < FieldCount; ++i)
    {
        snapshot.*Fields[i].member = coefficient(matrix, static_cast<unsigned long>(i));
    }
    return snapshot;
}


/* EN/RU: See matrix.hpp. / См. matrix.hpp. */
FVM_Result read_matrix(const FVM_Object &matrix, const FVM_Value &key, FVM_Value &out)
{
    const size_t index = field_index(key);
    if (index == FieldCount)
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_number(&out, coefficient(matrix, static_cast<unsigned long>(index)));
    return FVM_OK;
}


/* EN/RU: See matrix.hpp. / См. matrix.hpp. */
size_t matrix_arity(const FVM_Value &key)
{
    const MatrixMethod *method = find_method(key);
    return method ? method->maximum : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See matrix.hpp. / См. matrix.hpp. */
FVM_Result MatrixOperation::construct(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > FieldCount)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Matrix arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Affine values = Identity;
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value arg = args[i];
        const FVM_Result result = frame_.coerce_operand(arg, NumberType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        values.*Fields[i].member = arg.number;
    }
    return new_matrix_value(context, values, out);
}


/* EN/RU: See matrix.hpp. / См. matrix.hpp. */
FVM_Result MatrixOperation::write(FVM_Object &matrix, const FVM_Value &key, const FVM_Value &value)
{
    const size_t index = field_index(key);
    if (index == FieldCount)
    {
        const bool method = matrix_arity(key) != FVM_AVM2_NO_METHOD;
        return raise_error(matrix.owner, NativeReferenceError, "Cannot write Matrix property",
            method ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    FVM_Value number = value;
    const FVM_Result status = frame_.coerce_operand(number, NumberType, FVM_AVM2_NO_CLASS);
    if (status == FVM_OK)
    {
        matrix.indexed[static_cast<unsigned long>(index)] = number;
    }
    return status;
}


/* EN/RU: See matrix.hpp. / См. matrix.hpp. */
FVM_Result MatrixOperation::method(FVM_Object &matrix, const FVM_Value &key, size_t count,
                                    const FVM_Value *args, FVM_Value &out)
{
    const MatrixMethod *method = find_method(key);
    if (!method)
    {
        return FVM_NOT_FOUND;
    }
    if (count < method->minimum || count > method->maximum)
    {
        return raise_error(matrix.owner, NativeArgumentError, "Wrong number of Matrix arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_value_undefined(&out);
    if (core_name(key, "clone"))
    {
        return new_matrix_value(matrix.owner, matrix_snapshot(matrix), out);
    }
    if (core_name(key, "concat"))
    {
        FVM_Object *other = matrix_value(matrix.owner, args[0]);
        if (!other)
        {
            return raise_error(matrix.owner, NativeTypeError, "Matrix.concat requires a Matrix", FVM_AVM2_COERCION_ERROR);
        }
        assign(matrix, matrix_concatenate(matrix_snapshot(matrix), matrix_snapshot(*other)));
        return FVM_OK;
    }
    const bool invert = core_name(key, "invert");
    if (invert || core_name(key, "transformPoint") || core_name(key, "deltaTransformPoint") || core_name(key, "toString"))
    {
        return native_geometry(matrix, method->name, count, args, invert, out);
    }
    double values[5] = {0};
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value arg = args[i];
        const FVM_Result status = frame_.coerce_operand(arg, NumberType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        values[i] = arg.number;
    }
    assign(matrix, matrix_numeric(matrix_snapshot(matrix),key,values));
    return FVM_OK;
}


/* EN/RU: Contract/Договор — matrix.hpp. */
FVM_Affine matrix_numeric(FVM_Affine current, const FVM_Value &key, const double *values)
{
    FVM_Affine transform = Identity;
    if (core_name(key, "identity") || core_name(key, "createBox") || core_name(key, "createGradientBox"))
    {
        return core_name(key, "identity") ? transform : box(values, core_name(key, "createGradientBox"));
    }
    if (core_name(key, "rotate"))
    {
        transform.xx = transform.yy = std::cos(values[0]);
        transform.yx = std::sin(values[0]);
        transform.xy = -transform.yx;
        current = matrix_concatenate(current, transform);
    }
    else if (core_name(key, "scale"))
    {
        transform.xx = values[0];
        transform.yy = values[1];
        current = matrix_concatenate(current, transform);
    }
    else
    {
        current.x0 += values[0];
        current.y0 += values[1];
    }
    return current;
}
}
