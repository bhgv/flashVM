/* Copyright (c) 2026 bhgv
 * EN: Execute Matrix3D members in the shared AVM2 activation for interpreter and JIT.
 * RU: Исполнять члены Matrix3D в общей активации AVM2 для интерпретатора и JIT.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "matrix3d.hpp"
#include "vector3d.hpp"
#include "vector_value.hpp"
#include "../core/scene_numeric.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/scene3d.h"
#include <cstring>
#include <memory>

namespace fvm_avm2
{
namespace
{


/* EN: Describe a Matrix3D method and its positional arity.
 * RU: Описать метод Matrix3D и число позиционных аргументов. */
struct Signature
{
    const char *name; /* Exact public identifier. */
    size_t minimum;   /* Required positional arguments. */
    size_t maximum;   /* Full signature, including an optional pivot. */
};

const Signature Methods[] = {
    {"decompose", 0, 1}, {"recompose", 1, 2},
    {"clone", 0, 0}, {"identity", 0, 0}, {"invert", 0, 0}, {"transpose", 0, 0},
    {"interpolateTo", 2, 2},
    {"append", 1, 1}, {"prepend", 1, 1}, {"appendScale", 3, 3}, {"prependScale", 3, 3},
    {"appendTranslation", 3, 3}, {"prependTranslation", 3, 3},
    {"appendRotation", 2, 3}, {"prependRotation", 2, 3},
    {"transformVector", 1, 1}, {"deltaTransformVector", 1, 1}, {"transformVectors", 2, 2}
}; /* Implemented Player 10 methods. */


/* EN: Match an exact public method name, returning null when absent.
 * RU: Найти открытый метод по точному имени либо вернуть ноль. */
const Signature *signature(const FVM_Value &key)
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


/* EN: Keep the scalar authoring state with the live matrix, not its clip or
 * transient mathematical copies. Clones have new state derived from raw data.
 * RU: Хранить состояние скалярных свойств с живой матрицей, а не с клипом
 * или временной математической копией. Клоны получают новое состояние из rawData. */
struct Matrix3DResource
{
    Matrix3DData matrix;
    SpatialBasisState basis;

    explicit Matrix3DResource(const Matrix3DData &data) : matrix(data)
    {
        std::memset(&basis, 0, sizeof(basis));
    }
};


/* [GC:] EN: Release the private matrix resource during native finalization.
 * RU: Освободить закрытые данные матрицы при нативной финализации. */
void release_matrix3d(void *data)
{
    delete static_cast<Matrix3DResource *>(data);
}


/* EN: Accept either representation of an omitted nullable reference.
 * RU: Распознать обе формы отсутствующей ссылки. */
bool omitted(const FVM_Value &value)
{
    return value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED;
}


/* EN: Distinguish a required null parameter from a failed reference coercion.
 * RU: Отличать отсутствующий обязательный аргумент от ошибки приведения ссылки. */
FVM_Result argument_error(FVM_Context *context, const FVM_Value &value)
{
    return raise_error(context, NativeTypeError, "Invalid Matrix3D parameter",
        omitted(value) ? FVM_MATRIX3D_NULL_ARGUMENT : FVM_AVM2_COERCION_ERROR);
}


/* EN: Borrow only an owner-local Vector of Number, without converting other specializations.
 * RU: Заимствовать локальный Vector чисел без преобразования других специализаций. */
VectorValue *numbers(FVM_Context *context, const FVM_Value &value)
{
    VectorValue *vector = vector_value(context, value);
    return vector && vector->type == VectorNumberType ? vector : 0;
}


/* EN: Ignore missing or non-sixteen lengths. Copy full vectors in column order.
 * RU: Пропустить отсутствующий вектор или длину, отличную от 16. Копировать по столбцам. */
FVM_Result set_raw(FVM_Context *context, Matrix3DData &matrix, const FVM_Value &value)
{
    if (omitted(value))
    {
        return FVM_OK;
    }
    const VectorValue *source = numbers(context, value);
    if (!source)
    {
        return argument_error(context, value);
    }
    if (source->elements.size() == FVM_MATRIX3D_ELEMENTS)
    {
        for (size_t i = 0; i < FVM_MATRIX3D_ELEMENTS; ++i)
        {
            matrix.values[i] = fvm_scene_detail::coefficient(source->elements[i].number);
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
Matrix3DData *matrix3d_value(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *object = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    return object && object->owner == context && object->resource && object->release_resource == release_matrix3d &&
        object->resource_kind == FVM_RESOURCE_AVM2_MATRIX3D ?
        &static_cast<Matrix3DResource *>(object->resource)->matrix : 0;
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
const Matrix3DData &matrix3d_payload(const FVM_Object &receiver)
{
    return static_cast<const Matrix3DResource *>(receiver.resource)->matrix;
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
SpatialBasisState &matrix3d_spatial_basis(FVM_Object &receiver)
{
    return static_cast<Matrix3DResource *>(receiver.resource)->basis;
}


/* [GC:] EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result matrix3d_publish(FVM_Object &receiver, const Matrix3DData &candidate)
{
    const Matrix3DData &current = matrix3d_payload(receiver);
    if (std::memcmp(current.values, candidate.values, sizeof(candidate.values)) == 0)
    {
        return FVM_OK;
    }
    FVM_Scene3DMatrix matrix;
    std::memcpy(matrix.values, candidate.values, sizeof(matrix.values));
    FVM_Context *context = receiver.owner;
    const FVM_Result status = fvm_scene3d_matrix3d_set(context, &receiver, &matrix);
    return status == FVM_INVALID_ARGUMENT ? raise_error(context, NativeArgumentError,
        "Invalid spatial matrix", FVM_AVM2_SPATIAL_MATRIX_ERROR) : status;
}


/* [GC:] EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result new_matrix3d_value(FVM_Context *context, const Matrix3DData &data, FVM_Value &out)
{
    std::auto_ptr<Matrix3DResource> copy(new Matrix3DResource(data));
    FVM_Object *object = 0;
    const FVM_Result status = fvm_object_create(context, &object);
    if (status == FVM_OK)
    {
        object->resource_kind = FVM_RESOURCE_AVM2_MATRIX3D;
        object->resource = copy.release();
        object->release_resource = release_matrix3d;
        out = fvm_movieclip_storage::object(object);
    }
    return status;
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
bool matrix3d_member(const FVM_Value &key)
{
    return core_name(key, "determinant") || core_name(key, "position") ||
        core_name(key, "rawData") || signature(key);
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
size_t matrix3d_arity(const FVM_Value &key, bool is_static)
{
    if (is_static)
    {
        return core_name(key, "interpolate") ? 3 : FVM_AVM2_NO_METHOD;
    }
    const Signature *method = signature(key);
    return method ? method->maximum : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result Matrix3DOperation::construct(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > 1)
    {
        return raise_error(context, NativeArgumentError, "Matrix3D takes one optional vector", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    Matrix3DData matrix;
    const FVM_Result status = count ? set_raw(context, matrix, args[0]) : FVM_OK;
    return status == FVM_OK ? new_matrix3d_value(context, matrix, out) : status;
}


/* [GC:] EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result Matrix3DOperation::read(const Matrix3DData &matrix, const FVM_Value &key, FVM_Value &out)
{
    if (core_name(key, "determinant"))
    {
        fvm_value_number(&out, matrix.determinant());
        return FVM_OK;
    }
    if (core_name(key, "position"))
    {
        return new_vector3d_value(frame_.script_.context, matrix.position(), out);
    }
    if (!core_name(key, "rawData"))
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Value length = fvm_movieclip_storage::number(FVM_MATRIX3D_ELEMENTS);
    const FVM_Result status = VectorOperation(frame_).construct(NativeVectorNumber, 1, &length, out);
    if (status == FVM_OK)
    {
        VectorValue *copy = numbers(frame_.script_.context, out);
        if (!copy || copy->elements.size() != FVM_MATRIX3D_ELEMENTS)
        {
            return FVM_ERROR;
        }
        for (size_t i = 0; i < FVM_MATRIX3D_ELEMENTS; ++i)
        {
            copy->elements.set_number(i, matrix.values[i]);
        }
    }
    return status;
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result Matrix3DOperation::write(FVM_Object &receiver, const FVM_Value &key, const FVM_Value &value)
{
    FVM_Context *context = frame_.script_.context;
    Matrix3DData matrix = matrix3d_payload(receiver);
    if (core_name(key, "rawData"))
    {
        const FVM_Result status = set_raw(context, matrix, value);
        return status == FVM_OK ? matrix3d_publish(receiver, matrix) : status;
    }
    if (core_name(key, "position"))
    {
        if (!omitted(value))
        {
            const FVM_Object *source = vector3d_value(context, value);
            if (!source)
            {
                return argument_error(context, value);
            }
            matrix.set_position(vector3d_snapshot(*source));
        }
        return matrix3d_publish(receiver, matrix);
    }
    return raise_error(context, NativeReferenceError, "Cannot write Matrix3D property",
        matrix3d_member(key) ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result Matrix3DOperation::vertices(const Matrix3DData &matrix, const FVM_Value *args)
{
    Script &script = frame_.script_;
    const VectorValue *input = numbers(script.context, args[0]);
    VectorValue *output = numbers(script.context, args[1]);
    if (!input || !output)
    {
        return argument_error(script.context, args[input ? 1 : 0]);
    }
    const size_t count = input->elements.size() - input->elements.size() % FVM_MATRIX3D_COMPONENTS;
    FVM_Result status = charge_byte_array(script, count * sizeof(FVM_Value));
    if (status != FVM_OK)
    {
        return status;
    }
    if (output->elements.size() < count)
    {
        FVM_Value key;
        fvm_value_string(&key, "length");
        const FVM_Value length = fvm_movieclip_storage::number(static_cast<double>(count));
        status = VectorOperation(frame_).write(*output, key, length);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    for (size_t i = 0; i < count; i += FVM_MATRIX3D_COMPONENTS)
    {
        const Vector3DData point = {input->elements[i].number, input->elements[i + 1].number,
            input->elements[i + 2].number, 0};
        const Vector3DData transformed = matrix.transform(point, false, true);
        output->elements.set_number(i, transformed.x);
        output->elements.set_number(i + 1, transformed.y);
        output->elements.set_number(i + 2, transformed.z);
    }
    return FVM_OK;
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result Matrix3DOperation::modify(FVM_Object &receiver, const FVM_Value &key, size_t count, const FVM_Value *args)
{
    FVM_Context *context = frame_.script_.context;
    const bool rotation = core_name(key, "appendRotation") || core_name(key, "prependRotation");
    const bool prepend = core_name(key, "prependRotation") || core_name(key, "prependTranslation") ||
        core_name(key, "prependScale");
    double coordinates[FVM_MATRIX3D_COMPONENTS] = {0};
    const size_t numeric = rotation ? 1 : FVM_MATRIX3D_COMPONENTS;
    for (size_t i = 0; i < numeric; ++i)
    {
        FVM_Value number = args[i];
        const FVM_Result status = frame_.coerce_operand(number, NumberType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        coordinates[i] = number.number;
    }
    /* EN: Read current coefficients after any valueOf callback has returned.
     * RU: Прочитать текущие коэффициенты после возможного callback valueOf. */
    Matrix3DData matrix = matrix3d_payload(receiver);
    if (rotation)
    {
        const FVM_Object *axis = vector3d_value(context, args[1]);
        if (!axis)
        {
            return argument_error(context, args[1]);
        }
        Vector3DData pivot = {0, 0, 0, 0};
        if (count == 3 && !omitted(args[2]))
        {
            const FVM_Object *point = vector3d_value(context, args[2]);
            if (!point)
            {
                return argument_error(context, args[2]);
            }
            pivot = vector3d_snapshot(*point);
        }
        matrix.rotate(coordinates[0], vector3d_snapshot(*axis), pivot, prepend);
        return matrix3d_publish(receiver, matrix);
    }
    const Vector3DData xyz = {coordinates[0], coordinates[1], coordinates[2], 0};
    if (core_name(key, "appendScale") || core_name(key, "prependScale"))
    {
        if (xyz.x == 0 || xyz.y == 0 || xyz.z == 0)
        {
            return raise_error(context, NativeArgumentError, "Scale cannot be zero", FVM_MATRIX3D_ZERO_SCALE);
        }
        matrix.scale(xyz, prepend);
    }
    else
    {
        matrix.translate(xyz, prepend);
    }
    return matrix3d_publish(receiver, matrix);
}


/* EN/RU: See matrix3d.hpp. / См. matrix3d.hpp. */
FVM_Result Matrix3DOperation::method(FVM_Object &receiver, const FVM_Value &key, size_t count,
                                     const FVM_Value *args, FVM_Value &out)
{
    const Signature *method = signature(key);
    if (!method)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = frame_.script_.context;
    if (count < method->minimum || count > method->maximum)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Matrix3D arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_value_undefined(&out);
    if (core_name(key, "decompose") || core_name(key, "recompose"))
    {
        return components(receiver, core_name(key, "recompose"), count, args, out);
    }
    if (core_name(key, "clone"))
    {
        return new_matrix3d_value(context, matrix3d_payload(receiver), out);
    }
    if (core_name(key, "interpolateTo"))
    {
        return interpolate(&receiver, count, args, out);
    }
    Matrix3DData matrix = matrix3d_payload(receiver);
    if (core_name(key, "identity"))
    {
        matrix = Matrix3DData();
    }
    else if (core_name(key, "invert"))
    {
        fvm_value_boolean(&out, matrix.invert());
    }
    else if (core_name(key, "transpose"))
    {
        matrix.transpose();
    }
    else if (core_name(key, "append") || core_name(key, "prepend"))
    {
        const Matrix3DData *other = matrix3d_value(context, args[0]);
        if (!other)
        {
            return argument_error(context, args[0]);
        }
        matrix.compose(*other, core_name(key, "prepend"));
    }
    else if (core_name(key, "transformVector") || core_name(key, "deltaTransformVector"))
    {
        const FVM_Object *point = vector3d_value(context, args[0]);
        if (!point)
        {
            return argument_error(context, args[0]);
        }
        const Vector3DData result = matrix.transform(vector3d_snapshot(*point), core_name(key, "deltaTransformVector"));
        return new_vector3d_value(context, result, out);
    }
    else if (core_name(key, "transformVectors"))
    {
        return vertices(matrix, args);
    }
    else
    {
        return modify(receiver, key, count, args);
    }
    return matrix3d_publish(receiver, matrix);
}
}
