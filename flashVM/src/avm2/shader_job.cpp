/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed ShaderJob slots, property dispatch and synchronous admission.
 * RU: Управляемые поля ShaderJob, диспетчер свойств и синхронный допуск.
 */
#include "shader_job.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Fixed field index; five is the end marker.
 * RU: Индекс фиксированного поля; пять — конечный маркер. */
size_t field(const FVM_Value &name)
{
    const char *const fields[] = {"shader", "target", "width", "height", "progress"};
    size_t i = 0;
    for (; i < sizeof(fields) / sizeof(fields[0]); ++i)
    {
        if (core_name(name, fields[i]))
        {
            break;
        }
    }
    return i;
}


/* [GC:] EN: Convert one rooted assignment before storing the typed field.
 * RU: Преобразовать удержанное присваивание до записи типизированного поля. */
FVM_Result convert(FVM_Context *context, size_t index, FVM_Value &value)
{
    const Type types[] = {ShaderType, ObjectType, IntType, IntType};
    const FVM_Result status = coerce(context, value, types[index]);
    if (status == FVM_ERROR)
    {
        return raise_error(context, NativeTypeError, "Invalid ShaderJob value", FVM_AVM2_COERCION_ERROR);
    }
    return status == FVM_OK ? fvm_native_result(context, FVM_OK, &value) : status;
}
}


/* EN/RU: See shader_job.hpp. / См. shader_job.hpp. */
bool shader_job_property(const FVM_Value &name)
{
    return field(name) < 5U;
}


/* EN/RU: See shader_job.hpp. / См. shader_job.hpp. */
size_t shader_job_arity(const FVM_Value &name)
{
    return core_name(name, "start") ? 1U : core_name(name, "cancel") ? 0U : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See shader_job.hpp. / См. shader_job.hpp. */
FVM_Result construct_shader_job(FVM_Context *context, size_t count,
                               const FVM_Value *args, FVM_Value &out)
{
    if (count > 4)
    {
        return raise_error(context, NativeArgumentError, "Wrong ShaderJob constructor arity",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(4);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = object(0);
    values[1] = object(0);
    values[2] = number(0);
    values[3] = number(0);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result status = convert(context, i, values[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Value created;
    const FVM_Result status = new_library_value(context, NativeShaderJob, created);
    if (status == FVM_OK)
    {
        FVM_ObjectRootScope root(context, created.object);
        for (size_t i = 0; i < 4; ++i)
        {
            created.object->indexed[LibraryFirst + i] = values[i];
        }
        created.object->indexed[LibraryFifth] = number(0);
        out = created;
    }
    return status;
}


/* EN/RU: See shader_job.hpp. / См. shader_job.hpp. */
FVM_Result read_shader_job(FVM_Object &job, const FVM_Value &name, FVM_Value &out)
{
    const size_t index = field(name);
    if (index >= 5)
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&job, LibraryFirst + index);
    return FVM_OK;
}


/* EN/RU: See shader_job.hpp. / См. shader_job.hpp. */
FVM_Result write_shader_job(FVM_Object &job, const FVM_Value &name, const FVM_Value &value)
{
    const size_t index = field(name);
    if (index >= 4)
    {
        return raise_error(job.owner, NativeReferenceError, "Read-only or missing ShaderJob field",
            index == 4 ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    fvm_detail::vector<FVM_Value> retained(1);
    FVM_ValueVectorRootScope roots(job.owner, retained);
    retained[0] = value;
    const FVM_Result status = convert(job.owner, index, retained[0]);
    if (status == FVM_OK)
    {
        job.indexed[LibraryFirst + index] = retained[0];
    }
    return status;
}


/* EN/RU: See shader_job.hpp. / См. shader_job.hpp. */
FVM_Result call_shader_job(FVM_Object &job, const FVM_Value &name, size_t count,
                          const FVM_Value *args, FVM_Value &out)
{
    const size_t arity = shader_job_arity(name);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (count > arity)
    {
        return raise_error(job.owner, NativeArgumentError, "Wrong ShaderJob method arity",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!arity)
    {
        /* EN: No in-flight asynchronous job in this profile.
         * RU: В этом профиле нет выполняющегося асинхронного задания. */
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    FVM_Value wait;
    fvm_value_boolean(&wait, 0);
    if (count)
    {
        wait = args[0];
    }
    const FVM_Result status = coerce(job.owner, wait, BooleanType);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!wait.boolean)
    {
        return raise_error(job.owner, NativeIllegalOperationError, "Asynchronous ShaderJob is not implemented",
                           FVM_AVM2_UNIMPLEMENTED_METHOD_ERROR);
    }
    const FVM_Result result = run_shader_job(job);
    if (result == FVM_OK)
    {
        fvm_value_undefined(&out);
    }
    return result;
}
}
