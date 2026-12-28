/* Copyright (c) 2026 bhgv
 * [GC:] EN: Snapshot execution fields without exposing the private Shader copy.
 * RU: Снять поля исполнения, не раскрывая закрытую копию Shader.
 */
#include "shader_snapshot.hpp"
#include "../core/pbj_work.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/array_generic.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/pbj_info.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Own the decoder until all borrowed wire names are consumed.
 * RU: Владеть декодером до использования всех заимствованных имён. */
struct Program
{
    FVM_Pbj *value;

    Program() : value(0)
    {
    }

    ~Program()
    {
        fvm_pbj_close(value);
    }

  private:
    Program(const Program &);
    Program &operator=(const Program &);
};


/* [GC:] EN: Copy the array's own cells and length without getters or
 * conversion. Preserve holes instead of turning them into explicit nulls.
 * RU: Скопировать собственные ячейки и длину без getter или приведения.
 * Сохранить пропуски, не превращая их в явный null. */
FVM_Result copy_parameter(FVM_Context *context, const FVM_Value &source,
    FVM_ExecutionWorkScope &work, size_t &remaining, FVM_Value &out)
{
    if (source.type != FVM_VALUE_OBJECT || !source.object ||
        source.object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        out = source;
        return FVM_OK;
    }
    long length = 0;
    FVM_Result status = fvm_array_legacy_length(context, source.object, &length);
    if (status != FVM_OK)
    {
        return status;
    }
    if (length < 0 || static_cast<unsigned long>(length) > remaining / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    remaining -= static_cast<size_t>(length) * sizeof(FVM_Value);
    FVM_Object *array = 0;
    status = fvm_array_create_like(context, 0, static_cast<unsigned long>(length), &array, true);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, array);
    for (long i = 0; i < length; ++i)
    {
        status = work.step();
        const Slots::const_iterator cell = source.object->indexed.find(static_cast<unsigned long>(i));
        if (status == FVM_OK && cell != source.object->indexed.end())
        {
            status = fvm_array_store_own(context, array, static_cast<unsigned long>(i), cell->second);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    out = object(array);
    return FVM_OK;
}


/* [GC:] EN: Copy only fields used by the executor. Original image inputs
 * stay retained; parameter arrays become private copies.
 * RU: Копировать только поля, нужные исполнителю. Исходные входные
 * изображения удерживаются; массивы параметров становятся частными копиями. */
FVM_Result descriptor(FVM_Context *context, const FVM_Value &source, GlobalNative id,
    FVM_ExecutionWorkScope &work, size_t &remaining, FVM_Value &out)
{
    if (library_value_id(context, source) != id)
    {
        /* EN: Preserve replacement bindings so execution applies its normal
         * parameter defaults or texture validation.
         * RU: Сохранить заменённые привязки для обычного восстановления
         * умолчаний параметров или проверки текстур при исполнении. */
        out = source;
        return FVM_OK;
    }
    FVM_Value value;
    FVM_Result status = new_library_value(context, id, value);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, value.object);
    const unsigned long last = id == NativeShaderInput ? LibraryFifth : LibraryThird;
    for (unsigned long slot = LibraryFirst; slot <= last; ++slot)
    {
        FVM_Value field = load_slot(source.object, slot);
        if (id == NativeShaderParameter && slot == LibraryThird)
        {
            status = copy_parameter(context, field, work, remaining, field);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        value.object->indexed[slot] = field;
    }
    out = value;
    return FVM_OK;
}


/* [GC:] EN: Copy the declared dynamic bindings by their exact PBJ names.
 * RU: Копировать объявленные динамические привязки по точным именам PBJ. */
FVM_Result bindings(FVM_Object &source, FVM_Object &target, const FVM_Pbj *program,
    FVM_ExecutionWorkScope &work, size_t &remaining)
{
    FVM_Context *context = source.owner;
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    const size_t records = fvm_pbj_record_count(program);
    for (size_t i = 0; i < records; ++i)
    {
        FVM_Result status = work.step();
        FVM_PbjParameterInfo param;
        if (status == FVM_OK)
        {
            status = fvm_pbj_parameter_info(program, i, &param);
        }
        if (status == FVM_NOT_FOUND)
        {
            continue;
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (param.kind == FVM_PBJ_PARAMETER_OUTPUT ||
            (param.name_size == 9U && std::memcmp(param.name, "_OutCoord", 9U) == 0))
        {
            continue;
        }
        status = fvm_native_result(context, fvm_value_string_bytes(&values[0],
            reinterpret_cast<const char *>(param.name), param.name_size), &values[0]);
        if (status == FVM_OK)
        {
            status = read_dynamic(&source, values[0], values[1]);
        }
        if (status == FVM_NOT_FOUND)
        {
            continue;
        }
        if (status != FVM_OK)
        {
            return status;
        }
        const GlobalNative id = param.kind == FVM_PBJ_PARAMETER_TEXTURE ? NativeShaderInput : NativeShaderParameter;
        status = descriptor(context, values[1], id, work, remaining, values[2]);
        if (status == FVM_OK)
        {
            status = write_dynamic(context, &target, values[0], values[2]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Keep the already private, immutable program bytes and detached
 * executor bindings; omit nonexecution metadata which the copy never exposes.
 * RU: Удержать уже закрытые неизменяемые байты программы и отдельные
 * привязки исполнителя; не копировать метаданные, недоступные извне. */
FVM_Result copy_data(FVM_Object &source, FVM_Value &out)
{
    FVM_Context *context = source.owner;
    const FVM_Value bytes_value = load_slot(&source, LibraryFirst);
    const ByteArray *bytes = local_byte_array(context, bytes_value);
    if (!bytes || bytes->data.empty())
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    const size_t limit = byte_array_limit(context);
    if (bytes->data.size() > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    size_t remaining = limit - bytes->data.size();
    FVM_Result status = charge_byte_array(work, bytes->data.size());
    Program program;
    if (status == FVM_OK)
    {
        status = fvm_pbj_open_diagnostic_poll(bytes->data.begin(), bytes->data.size(), &program.value, 0, 0,
            fvm_pbj_owner_prepare, &work);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value value;
    status = new_library_value(context, NativeShaderData, value);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, value.object);
    value.object->indexed[LibraryFirst] = bytes_value;
    status = bindings(source, *value.object, program.value, work, remaining);
    if (status == FVM_OK)
    {
        out = value;
    }
    return status;
}
}


/* EN/RU: See shader_snapshot.hpp. / См. shader_snapshot.hpp. */
FVM_Result snapshot_shader(FVM_Context *context, const FVM_Value &source, FVM_Value &out)
{
    if (source.type == FVM_VALUE_NULL || source.type == FVM_VALUE_UNDEFINED)
    {
        out = object(0);
        return FVM_OK;
    }
    if (library_value_id(context, source) != NativeShader)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value value;
    FVM_Result status = new_library_value(context, NativeShader, value);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, value.object);
    const FVM_Value data = load_slot(source.object, LibraryFirst);
    value.object->indexed[LibraryFirst] = object(0);
    value.object->indexed[LibrarySecond] = load_slot(source.object, LibrarySecond);
    if (data.type != FVM_VALUE_NULL && data.type != FVM_VALUE_UNDEFINED)
    {
        if (library_value_id(context, data) != NativeShaderData)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value copy;
        status = copy_data(*data.object, copy);
        if (status == FVM_OK)
        {
            value.object->indexed[LibraryFirst] = copy;
        }
    }
    if (status == FVM_OK)
    {
        out = value;
    }
    return status;
}
}
