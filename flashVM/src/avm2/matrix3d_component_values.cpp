/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert between AVM2 Vector.<Vector3D> and independent Matrix3D components.
 * RU: Преобразовывать Vector.<Vector3D> AVM2 в независимые компоненты Matrix3D и обратно.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "matrix3d.hpp"
#include "matrix3d_components.hpp"
#include "vector3d.hpp"
#include "vector_value.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Distinguish a missing style from an incorrect case-sensitive string.
 * RU: Отличать отсутствующий стиль от неверного имени с учётом регистра. */
FVM_Result parse_style(FVM_Context *context, const FVM_Value &name, OrientationStyle &style)
{
    if (name.type == FVM_VALUE_NULL || name.type == FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeTypeError, "Missing orientationStyle", FVM_MATRIX3D_NULL_ARGUMENT);
    }
    if (core_name(name, "eulerAngles"))
    {
        style = EulerAngles;
    }
    else if (core_name(name, "axisAngle"))
    {
        style = AxisAngle;
    }
    else if (core_name(name, "quaternion"))
    {
        style = Quaternion;
    }
    else
    {
        return raise_error(context, NativeError, "Invalid orientation style", FVM_MATRIX3D_INVALID_STYLE);
    }
    return FVM_OK;
}


/* [GC:] EN: Keep the vector and every published component reachable through subsequent allocations.
 * RU: Сохранять достижимость вектора и всех созданных компонент при дальнейших выделениях. */
FVM_Result pack(Activation &frame, FVM_Context *context, const Matrix3DComponents &parts, FVM_Value &out)
{
    const FVM_Value length = fvm_movieclip_storage::number(FVM_MATRIX3D_PARTS);
    FVM_Value result;
    FVM_Result status = VectorOperation(frame).construct(NativeVectorSpatial, 1, &length, result);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, result.object);
    VectorValue *target = vector_value(context, result);
    if (!target || target->type != VectorSpatialType || target->elements.size() != FVM_MATRIX3D_PARTS)
    {
        return FVM_ERROR;
    }
    const Vector3DData *values[] = {&parts.position, &parts.rotation, &parts.scale};
    for (size_t i = 0; i < FVM_MATRIX3D_PARTS; ++i)
    {
        FVM_Value value = target->elements[i];
        status = new_vector3d_value(context, *values[i], value);
        if (status == FVM_OK)
        {
            target->elements.set(i, value);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    out = result;
    return FVM_OK;
}


/* EN: Copy exactly the first three typed elements. Short vectors and null entries fail without mutation.
 * RU: Скопировать первые три типизированных элемента. Короткий вектор или null не меняют матрицу. */
bool unpack(FVM_Context *context, const VectorValue &source, Matrix3DComponents &parts)
{
    if (source.elements.size() < FVM_MATRIX3D_PARTS)
    {
        return false;
    }
    Vector3DData *values[] = {&parts.position, &parts.rotation, &parts.scale};
    for (size_t i = 0; i < FVM_MATRIX3D_PARTS; ++i)
    {
        const FVM_Object *item = vector3d_value(context, source.elements[i]);
        if (!item)
        {
            return false;
        }
        *values[i] = vector3d_snapshot(*item);
    }
    return true;
}
}


/* [GC:] EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result Matrix3DOperation::components(FVM_Object &receiver, bool recompose, size_t count,
                                         const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const VectorValue *source = recompose ? vector_value(context, args[0]) : 0;
    if (recompose && (!source || source->type != VectorSpatialType))
    {
        const bool empty = args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED;
        return raise_error(context, NativeTypeError, "Expected Vector.<Vector3D>",
            empty ? FVM_MATRIX3D_NULL_ARGUMENT : FVM_AVM2_COERCION_ERROR);
    }
    OrientationStyle style = EulerAngles;
    const size_t index = recompose ? 1 : 0;
    if (count > index)
    {
        FVM_Value name = args[index];
        FVM_Result result = frame_.coerce_operand(name, StringType, FVM_AVM2_NO_CLASS);
        if (result == FVM_OK)
        {
            result = parse_style(context, name, style);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    Matrix3DComponents parts;
    Matrix3DData matrix = matrix3d_payload(receiver);
    if (!recompose)
    {
        matrix3d_decompose(matrix, style, parts);
        return pack(frame_, context, parts, out);
    }
    const bool present = unpack(context, *source, parts);
    if (present && !matrix3d_recompose(matrix, style, parts))
    {
        return raise_error(context, NativeArgumentError, "Invalid quaternion", FVM_MATRIX3D_INVALID_ROTATION);
    }
    fvm_value_boolean(&out, present);
    return present ? matrix3d_publish(receiver, matrix) : FVM_OK;
}
}
