/* Copyright (c) 2026 bhgv
 * EN: Project points and packed vertices using homogeneous Matrix3D coordinates.
 * RU: Проецировать точки и упакованные вершины в однородных координатах Matrix3D.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "matrix3d.hpp"
#include "utils3d.hpp"
#include "vector3d.hpp"
#include "vector_value.hpp"
#include "../core/scene_numeric.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Distinguish missing required references from incorrectly typed objects.
 * RU: Отличать отсутствующие обязательные ссылки от объектов неподходящего типа. */
FVM_Result argument_error(FVM_Context *context, const FVM_Value &value)
{
    const bool absent = value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED;
    return raise_error(context, NativeTypeError, "Invalid Utils3D argument",
                       absent ? FVM_MATRIX3D_NULL_ARGUMENT : FVM_AVM2_COERCION_ERROR);
}


/* EN: Grow a short destination through the shared Vector path. Preserve extra components.
 * RU: Увеличить короткий выходной буфер через общий путь Vector, сохранив лишние компоненты. */
FVM_Result ensure_length(Activation &frame, VectorValue &target, size_t required)
{
    if (target.elements.size() >= required)
    {
        return FVM_OK;
    }
    FVM_Value key, value;
    fvm_value_string(&key, "length");
    fvm_value_number(&value, static_cast<double>(required));
    return VectorOperation(frame).write(target, key, value);
}


/* EN: Write xy pairs and update only t in each UVT triple. Input may also be an output,
 * so load complete triples by index after both potential reallocations.
 * RU: Записать пары xy и обновить только t в тройках UVT. Вход может совпадать с выходом,
 * поэтому читать целые тройки по индексу после обоих возможных перемещений буферов. */
FVM_Result project_vertices(Activation &frame, Script &script, const Matrix3DData &matrix,
                            const VectorValue &input, VectorValue &screen, VectorValue &uvt)
{
    const size_t size = input.elements.size();
    const size_t vertices = size / FVM_MATRIX3D_COMPONENTS;
    const size_t pairs = vertices * 2;
    FVM_Result status = charge_byte_array(script, size * sizeof(FVM_Value));
    if (status == FVM_OK)
    {
        status = ensure_length(frame, uvt, size);
    }
    if (status == FVM_OK)
    {
        status = ensure_length(frame, screen, pairs);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    for (size_t i = 0; i < vertices; ++i)
    {
        const size_t base = i * FVM_MATRIX3D_COMPONENTS;
        const Vector3DData point = {input.elements[base].number, input.elements[base + 1].number,
            input.elements[base + 2].number, 1};
        const Vector3DData projected = project_point(matrix, point);
        fvm_value_number(&screen.elements[i * 2], projected.x);
        fvm_value_number(&screen.elements[i * 2 + 1], projected.y);
        fvm_value_number(&uvt.elements[base + 2], 1.0 / projected.w);
    }
    return FVM_OK;
}
}


/* EN/RU: See utils3d.hpp. / См. utils3d.hpp. */
size_t utils3d_arity(const FVM_Value &key)
{
    return core_name(key, "projectVector") ? 2 : core_name(key, "projectVectors") ? 4 : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See utils3d.hpp. / См. utils3d.hpp. */
Vector3DData project_point(const Matrix3DData &matrix, const Vector3DData &point)
{
    /* EN: The Player rounds the projection reciprocal to binary32 before scaling xyz.
     * The texture depth is a separate Number division. Preserve IEEE results for zero depth.
     * RU: Проигрыватель округляет обратную глубину до binary32 перед умножением xyz.
     * Для текстурной глубины служит отдельное деление Number. При нуле сохранить результат IEEE. */
    Vector3DData projected = matrix.transform(point, false);
    const float reciprocal = fvm_scene_detail::coefficient(1.0 / projected.w);
    projected.x = fvm_scene_detail::coefficient(projected.x * reciprocal);
    projected.y = fvm_scene_detail::coefficient(projected.y * reciprocal);
    projected.z = fvm_scene_detail::coefficient(projected.z * reciprocal);
    return projected;
}


/* [GC:] EN/RU: See utils3d.hpp. / См. utils3d.hpp. */
FVM_Result call_utils3d(Activation &frame, Script &script, const FVM_Value &key,
                        size_t count, const FVM_Value *args, FVM_Value &out)
{
    const size_t arity = utils3d_arity(key);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (count != arity)
    {
        return raise_error(script.context, NativeArgumentError, "Wrong number of Utils3D arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const Matrix3DData *matrix = matrix3d_value(script.context, args[0]);
    if (!matrix)
    {
        return argument_error(script.context, args[0]);
    }
    if (core_name(key, "projectVector"))
    {
        const FVM_Object *point = vector3d_value(script.context, args[1]);
        if (!point)
        {
            return argument_error(script.context, args[1]);
        }
        return new_vector3d_value(script.context, project_point(*matrix, vector3d_snapshot(*point)), out);
    }
    VectorValue *vectors[3];
    for (size_t i = 0; i < count - 1; ++i)
    {
        vectors[i] = vector_value(script.context, args[i + 1]);
        if (!vectors[i] || vectors[i]->type != VectorNumberType)
        {
            return argument_error(script.context, args[i + 1]);
        }
    }
    const FVM_Result status = project_vertices(frame, script, *matrix, *vectors[0], *vectors[1], *vectors[2]);
    if (status == FVM_OK)
    {
        fvm_value_undefined(&out);
    }
    return status;
}
}
