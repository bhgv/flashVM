/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed Shader and descriptor properties; no GPU or CPU rendering.
 * RU: Управляемые поля Shader и описаний; без GPU/CPU-рендеринга.
 */
#include "shader_value.hpp"
#include "shader_job.hpp"
#include "shader_filter.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "library_values.hpp"
#include "instance.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/pbj_info.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Return the slot offset of a declared property, or -1.
 * RU: Вернуть смещение объявленного поля или -1. */
int shader_slot(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeShader)
    {
        if (core_name(name, "data"))
        {
            return 0;
        }
        if (core_name(name, "precisionHint"))
        {
            return 1;
        }
    }
    else if (id == NativeShaderParameter)
    {
        if (core_name(name, "index"))
        {
            return 0;
        }
        if (core_name(name, "type"))
        {
            return 1;
        }
        if (core_name(name, "value"))
        {
            return 2;
        }
    }
    else if (id == NativeShaderInput)
    {
        const char *const fields[] = {"index", "channels", "width", "height", "input"};
        for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
        {
            if (core_name(name, fields[i]))
            {
                return static_cast<int>(i);
            }
        }
    }
    return -1;
}


/* [GC:] EN: Coerce a rooted new value before updating a traced slot.
 * RU: Преобразовать удерживаемое новое значение до изменения трассируемой ячейки. */
FVM_Result set_slot(FVM_Object &owner, unsigned long slot, Type type, const FVM_Value &value)
{
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(owner.owner, values);
    values[0] = value;
    FVM_Result result = coerce(owner.owner, values[0], type);
    if (result != FVM_OK)
    {
        return result == FVM_ERROR ?
            raise_error(owner.owner, NativeTypeError, "Invalid Shader property value", FVM_AVM2_COERCION_ERROR) : result;
    }
    result = fvm_native_result(owner.owner, FVM_OK, &values[0]);
    if (result == FVM_OK)
    {
        owner.indexed[slot] = values[0];
    }
    return result;
}
}


/* EN/RU: See shader_value.hpp. / См. shader_value.hpp. */
bool shader_fixed(GlobalNative id, const FVM_Value &name)
{
    return (id == NativeShaderFilter && shader_filter_property(name)) ||
        (id == NativeShaderJob && shader_job_property(name)) || shader_slot(id, name) >= 0 || (id == NativeShader && core_name(name, "byteCode"));
}


/* EN/RU: See shader_value.hpp. / См. shader_value.hpp. */
FVM_Result read_shader_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeShaderPrecision)
    {
        if (core_name(name, "FULL"))
        {
            return fvm_value_string(&out, "full");
        }
        if (core_name(name, "FAST"))
        {
            return fvm_value_string(&out, "fast");
        }
    }
    if (id == NativeShaderParameterType)
    {
        const char *const fields[] = {"FLOAT", "FLOAT2", "FLOAT3", "FLOAT4",
            "MATRIX2X2", "MATRIX3X3", "MATRIX4X4", "INT", "INT2", "INT3", "INT4",
            0, "BOOL", "BOOL2", "BOOL3", "BOOL4"};
        for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
        {
            if (fields[i] && core_name(name, fields[i]))
            {
                return fvm_value_string(&out, fvm_pbj_type_name(static_cast<FVM_PbjType>(i + 1U)));
            }
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See shader_value.hpp. / См. shader_value.hpp. */
FVM_Result read_shader_value(FVM_Context *context, const FVM_Value &receiver,
                            GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeShaderFilter)
    {
        return read_shader_filter(*receiver.object, name, out);
    }
    if (id == NativeShaderJob)
    {
        return read_shader_job(*receiver.object, name, out);
    }
    const int slot = shader_slot(id, name);
    if (slot >= 0)
    {
        out = load_slot(receiver.object, LibraryFirst + slot);
        return FVM_OK;
    }
    if (id == NativeShader && core_name(name, "byteCode"))
    {
        return raise_error(context, NativeReferenceError, "Shader.byteCode is write-only", FVM_AVM2_SEALED_READ_ERROR);
    }
    return shader_dynamic(id) ? read_dynamic(receiver.object, name, out) : FVM_NOT_FOUND;
}


/* EN/RU: See shader_value.hpp. / См. shader_value.hpp. */
FVM_Result construct_shader_value(FVM_Context *context, GlobalNative id, size_t count,
                                 const FVM_Value *args, FVM_Value &out)
{
    if (id == NativeShaderFilter)
    {
        return construct_shader_filter(context, count, args, out);
    }
    if (id == NativeShaderJob)
    {
        return construct_shader_job(context, count, args, out);
    }
    if (id == NativeShaderData)
    {
        return count == 1 ? shader_data_create(context, args[0], out) :
            raise_error(context, NativeArgumentError, "ShaderData requires one ByteArray", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (count > (id == NativeShader ? 1U : 0U))
    {
        return raise_error(context, NativeArgumentError, "Wrong Shader constructor arity", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value value;
    FVM_Result status = new_library_value(context, id, value);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, value.object);
    if (id == NativeShader)
    {
        value.object->indexed[LibraryFirst] = object(0);
        FVM_Value precision;
        fvm_value_string(&precision, "full");
        value.object->indexed[LibrarySecond] = precision;
        if (count && args[0].type != FVM_VALUE_NULL && args[0].type != FVM_VALUE_UNDEFINED)
        {
            FVM_Value data;
            status = shader_data_create(context, args[0], data);
            if (status == FVM_OK)
            {
                value.object->indexed[LibraryFirst] = data;
            }
        }
    }
    else if (id == NativeShaderParameter)
    {
        value.object->indexed[LibraryFirst] = number(0);
        value.object->indexed[LibrarySecond] = object(0);
        value.object->indexed[LibraryThird] = object(0);
    }
    else if (id == NativeShaderInput)
    {
        for (unsigned long i = 0; i < 4; ++i)
        {
            value.object->indexed[LibraryFirst + i] = number(0);
        }
        value.object->indexed[LibraryFifth] = object(0);
    }
    if (status == FVM_OK)
    {
        out = value;
    }
    return status;
}


/* EN/RU: See shader_value.hpp. / См. shader_value.hpp. */
FVM_Result write_shader_value(FVM_Context *context, const FVM_Value &receiver,
                             GlobalNative id, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Object &owner = *receiver.object;
    if (id == NativeShaderFilter)
    {
        return write_shader_filter(owner, name, value);
    }
    if (id == NativeShaderJob)
    {
        return write_shader_job(owner, name, value);
    }
    const int slot = shader_slot(id, name);
    if (id == NativeShader && core_name(name, "byteCode"))
    {
        FVM_Value data;
        const FVM_Result status = shader_data_create(context, value, data);
        if (status == FVM_OK)
        {
            owner.indexed[LibraryFirst] = data;
        }
        return status;
    }
    if (slot >= 0)
    {
        if (id == NativeShader)
        {
            return set_slot(owner, LibraryFirst + slot, slot == 0 ? ShaderDataType : StringType, value);
        }
        if (id == NativeShaderParameter && slot == 2)
        {
            return set_slot(owner, LibraryThird, ArrayType, value);
        }
        if (id == NativeShaderInput && slot >= 2)
        {
            return set_slot(owner, LibraryFirst + slot, slot == 4 ? ObjectType : IntType, value);
        }
        return raise_error(context, NativeReferenceError, "Read-only Shader descriptor field", FVM_AVM2_READ_ONLY_ERROR);
    }
    if (shader_dynamic(id))
    {
        return write_dynamic(context, &owner, name, value);
    }
    return raise_error(context, NativeReferenceError, "Unknown sealed Shader property", FVM_AVM2_SEALED_WRITE_ERROR);
}
}
