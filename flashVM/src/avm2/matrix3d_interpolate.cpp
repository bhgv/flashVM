/* Copyright (c) 2026 bhgv
 * EN: Interpolate Matrix3D translation and orientation on the shared AVM2 call path.
 * RU: Интерполировать перенос и ориентацию Matrix3D на общем пути вызова AVM2.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "matrix3d.hpp"
#include "matrix3d_components.hpp"
#include <cmath>

namespace fvm_avm2
{
namespace
{


/* EN: Use a normalized linear blend when the sine of the arc is poorly conditioned.
 * RU: При плохой обусловленности синуса дуги нормализовать линейную комбинацию. */
const double ParallelCosine = 0.9995; /* Short-arc approximation threshold. */


/* EN: At fraction percent of the short arc between from and to, write a unit quaternion
 * to out even for nearly parallel inputs. Return false on a degenerate blend.
 * RU: На доле percent короткой дуги от from к to записать в out единичный кватернион
 * даже при почти параллельных входах. Вернуть false при вырождении результата. */
bool blend_rotation(const Vector3DData &from, const Vector3DData &to, double percent, Vector3DData &out)
{
    const double dot = from.dot(to) + from.w * to.w;
    const double cosine = std::fabs(dot);
    double a = 1 - percent;
    double b = percent;
    if (cosine <= ParallelCosine)
    {
        const double angle = std::acos(cosine);
        const double sine = std::sin(angle);
        a = std::sin(a * angle) / sine;
        b = std::sin(b * angle) / sine;
    }
    if (dot < 0)
    {
        b = -b;
    }
    const Vector3DData q = {
        a * from.x + b * to.x, a * from.y + b * to.y,
        a * from.z + b * to.z, a * from.w + b * to.w
    };
    const double norm = std::sqrt(q.dot(q) + q.w * q.w);
    if (!(norm > 0))
    {
        return false;
    }
    out = q;
    out.scale(1 / norm);
    out.w /= norm;
    return true;
}


/* EN: Raise a TypeError in context for a rejected value. Use source to distinguish
 * a missing fromMat from a missing toMat and report type mismatches separately.
 * RU: Выдать TypeError в context для отклонённого value. По source различать
 * отсутствие fromMat либо toMat, отдельно сообщать о несовпадении типов. */
FVM_Result matrix_error(FVM_Context *context, const FVM_Value &value, bool source)
{
    if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeTypeError,
            source ? "Parameter fromMat must be non-null." : "Parameter toMat must be non-null.",
            FVM_MATRIX3D_NULL_ARGUMENT);
    }
    return raise_error(context, NativeTypeError, "Expected a Matrix3D", FVM_AVM2_COERCION_ERROR);
}
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
bool matrix3d_interpolate(const Matrix3DData &source, const Matrix3DData &target,
                          double percent, Matrix3DData &out)
{
    /* EN: The original scale contributes to quaternion extraction but not to the result.
     * RU: Исходный масштаб влияет на вычисление кватерниона, но не переносится в результат. */
    Matrix3DComponents parts;
    if (!blend_rotation(matrix3d_raw_quaternion(source), matrix3d_raw_quaternion(target),
                        percent, parts.rotation))
    {
        return false;
    }
    Vector3DData first = source.position();
    Vector3DData second = target.position();
    first.scale(1 - percent);
    second.scale(percent);
    parts.position = first.add(second);
    const Vector3DData unit = {1, 1, 1, 0};
    parts.scale = unit;
    return matrix3d_recompose(out, Quaternion, parts);
}


/* [GC:] EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result Matrix3DOperation::interpolate(FVM_Object *receiver, size_t count,
                                          const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const size_t required = receiver ? 2 : 3;
    if (count != required)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Matrix3D interpolation arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const Matrix3DData *source = receiver ? &matrix3d_payload(*receiver) : matrix3d_value(context, args[0]);
    if (!source)
    {
        return matrix_error(context, args[0], true);
    }
    const FVM_Value &destination = args[count - 2];
    const Matrix3DData *target = matrix3d_value(context, destination);
    if (!target)
    {
        return matrix_error(context, destination, false);
    }
    FVM_Value percent = args[count - 1];
    const FVM_Result status = frame_.coerce_operand(percent, NumberType, FVM_AVM2_NO_CLASS);
    if (status != FVM_OK)
    {
        return status;
    }
    Matrix3DData result;
    if (!matrix3d_interpolate(*source, *target, percent.number, result))
    {
        return FVM_UNSUPPORTED;
    }
    if (!receiver)
    {
        return new_matrix3d_value(context, result, out);
    }
    fvm_value_undefined(&out);
    return matrix3d_publish(*receiver, result);
}
}
