/* Copyright (c) 2026 bhgv
 * [GC:] EN: Materialize PBJ metadata into GC-managed AVM2 data and descriptors.
 * The C decoder owns its bytes until all borrowed views have been copied.
 * RU: Материализовать метаданные PBJ в управляемые AVM2-описания.
 * C-декодер владеет байтами до копирования всех заимствованных представлений.
 */
#include "shader_value.hpp"
#include "../core/pbj_work.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "core_members.hpp"
#include "library_values.hpp"
#include "instance.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/pbj_info.h"
#include <algorithm>
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Scope-bound C decoder ownership, even on allocation exceptions.
 * RU: Владение C-декодером в пределах области, включая исключения выделения. */
struct Program
{
    FVM_Pbj *value;
    Program() : value(0) {}
    ~Program() { fvm_pbj_close(value); }
  private:
    Program(const Program &);
    Program &operator=(const Program &);
};


/* [GC:] EN: Copy counted wire text into managed string storage.
 * RU: Скопировать строку формата с длиной в управляемую строку. */
FVM_Result copied_text(FVM_Context *context, const unsigned char *data,
                       size_t size, FVM_Value &out)
{
    return fvm_native_result(context, fvm_value_string_bytes(&out,
        reinterpret_cast<const char *>(data), size), &out);
}


/* [GC:] EN: Write copied key and rooted value while preserving dynamic metadata.
 * RU: Записать скопированный ключ и удержанное значение динамических метаданных. */
FVM_Result set_text_key(FVM_Object &owner, const unsigned char *key,
                        size_t size, const FVM_Value &value)
{
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(owner.owner, values);
    values[0] = value;
    FVM_Result status = copied_text(owner.owner, key, size, values[1]);
    return status == FVM_OK ? write_dynamic(owner.owner, &owner, values[1], values[0]) : status;
}


/* [GC:] EN: Convert one wire metadata value. Global integer scalars are
 * scalar; other numeric values use dense, independently owned arrays.
 * RU: Преобразовать одно значение метаданных. Глобальный скаляр int —
 * число; остальные числовые значения — независимые плотные массивы. */
FVM_Result metadata_value(FVM_Context *context, const FVM_PbjMetadataInfo &info,
                          bool global, FVM_Value &out)
{
    if (info.type == FVM_PBJ_TYPE_STRING)
    {
        return copied_text(context, info.value.string.bytes, info.value.string.size, out);
    }
    if (global && info.type == FVM_PBJ_TYPE_INT)
    {
        out = number(static_cast<double>(info.value.integers[0]));
        return FVM_OK;
    }
    FVM_Object *array = 0;
    FVM_Result status = fvm_array_create_like(context, 0,
        static_cast<unsigned long>(info.cell_count), &array, true);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, array);
    for (size_t i = 0; i < info.cell_count; ++i)
    {
        FVM_Value cell;
        if (info.type <= FVM_PBJ_TYPE_MATRIX4X4)
        {
            double real = 0;
            status = fvm_pbj_binary32_number(info.value.float_bits[i], &real);
            if (status != FVM_OK)
            {
                return status;
            }
            cell = number(real);
        }
        else if (info.type >= FVM_PBJ_TYPE_BOOL)
        {
            fvm_value_boolean(&cell, info.value.integers[i] != 0);
        }
        else
        {
            cell = number(static_cast<double>(info.value.integers[i]));
        }
        status = fvm_array_store_own(context, array, static_cast<unsigned long>(i), cell);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    out = object(array);
    return FVM_OK;
}


/* [GC:] EN: Add one metadata value; never overwrite fixed native descriptor fields.
 * RU: Добавить одно значение метаданных, не перекрывая фиксированные нативные поля. */
FVM_Result add_metadata(FVM_Object &owner, GlobalNative id,
                        const FVM_PbjMetadataInfo &info)
{
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(owner.owner, values);
    FVM_Result status = copied_text(owner.owner, info.key.bytes, info.key.size, values[0]);
    if (status == FVM_OK && shader_fixed(id, values[0]))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (status == FVM_OK)
    {
        status = metadata_value(owner.owner, info, id == NativeShaderData, values[1]);
    }
    if (status == FVM_OK)
    {
        status = write_dynamic(owner.owner, &owner, values[0], values[1]);
    }
    if (status == FVM_OK && id == NativeShaderParameter && core_name(values[0], "defaultValue"))
    {
        if (values[1].type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        owner.indexed[LibraryThird] = values[1];
    }
    return status;
}


/* [GC:] EN: Build a fresh register or texture object with separate AS index.
 * RU: Создать новый объект регистра или текстуры с отдельным AS-индексом. */
FVM_Result make_descriptor(FVM_Context *context, const FVM_PbjParameterInfo &info,
                           size_t index, FVM_Value &out)
{
    const bool texture = info.kind == FVM_PBJ_PARAMETER_TEXTURE;
    const GlobalNative id = texture ? NativeShaderInput : NativeShaderParameter;
    FVM_Value created;
    FVM_Result status = construct_shader_value(context, id, 0, 0, created);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, created.object);
    created.object->indexed[LibraryFirst] = number(static_cast<double>(index));
    if (texture)
    {
        created.object->indexed[LibrarySecond] = number(info.texture_channels);
    }
    else
    {
        FVM_Value type;
        fvm_value_string(&type, fvm_pbj_type_name(info.type));
        created.object->indexed[LibrarySecond] = type;
    }
    FVM_Value name;
    status = copied_text(context, info.name, info.name_size, name);
    if (status == FVM_OK)
    {
        status = set_text_key(*created.object, reinterpret_cast<const unsigned char *>("name"), 4, name);
    }
    if (status == FVM_OK)
    {
        out = created;
    }
    return status;
}


/* [GC:] EN: Read global metadata and explicit name before parameter objects.
 * RU: Прочитать глобальные метаданные и явное имя до объектов параметров. */
FVM_Result global_metadata(FVM_Object &data, const FVM_Pbj *program,
                           FVM_ExecutionWorkScope &work)
{
    FVM_PbjRecord record;
    FVM_PbjRecord program_name;
    program_name.name = 0;
    program_name.name_size = 0;
    const size_t count = fvm_pbj_record_count(program);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Result status = work.step();
        if (status == FVM_OK)
        {
            status = fvm_pbj_record(program, i, &record);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (record.opcode == FVM_PBJ_OP_NAME)
        {
            program_name = record;
        }
        if ((record.opcode == FVM_PBJ_OP_META1 || record.opcode == FVM_PBJ_OP_META2) &&
            record.owner_record == FVM_PBJ_NO_OWNER)
        {
            FVM_PbjMetadataInfo info;
            status = fvm_pbj_metadata_info(program, i, &info);
            if (status == FVM_OK)
            {
                status = add_metadata(data, NativeShaderData, info);
            }
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    FVM_Value name;
    const FVM_Result status = program_name.name ?
        copied_text(data.owner, program_name.name, program_name.name_size, name) : fvm_value_string(&name, "");
    return status == FVM_OK ? set_text_key(data, reinterpret_cast<const unsigned char *>("name"), 4, name) : status;
}


/* [GC:] EN: Materialize input registers and textures; skip output and _OutCoord.
 * Keep the current owner rooted independently from potentially duplicate names.
 * RU: Создать входы и текстуры, пропуская выходы и _OutCoord. Удерживать
 * текущего владельца независимо от возможных повторяющихся имён. */
FVM_Result parameters(FVM_Object &data, const FVM_Pbj *program,
                      FVM_ExecutionWorkScope &work)
{
    fvm_detail::vector<FVM_Value> current(1);
    FVM_ValueVectorRootScope roots(data.owner, current);
    fvm_value_undefined(&current[0]);
    size_t owner = FVM_PBJ_NO_OWNER;
    size_t normal_index = 0;
    size_t texture_index = 0;
    const size_t count = fvm_pbj_record_count(program);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_PbjParameterInfo param;
        status = fvm_pbj_parameter_info(program, i, &param);
        if (status == FVM_OK)
        {
            owner = i;
            fvm_value_undefined(&current[0]);
            const bool hidden = param.kind == FVM_PBJ_PARAMETER_OUTPUT ||
                (param.name_size == 9U && std::memcmp(param.name, "_OutCoord", 9U) == 0);
            if (hidden)
            {
                continue;
            }
            const size_t ordinal = param.kind == FVM_PBJ_PARAMETER_TEXTURE ? texture_index++ : normal_index++;
            status = make_descriptor(data.owner, param, ordinal, current[0]);
            if (status == FVM_OK)
            {
                status = set_text_key(data, param.name, param.name_size, current[0]);
            }
        }
        else if (status == FVM_NOT_FOUND)
        {
            FVM_PbjMetadataInfo info;
            status = fvm_pbj_metadata_info(program, i, &info);
            if (status == FVM_OK)
            {
                if (owner == info.owner_record && owner != FVM_PBJ_NO_OWNER &&
                    library_value_id(data.owner, current[0]) == NativeShaderParameter)
                {
                    status = add_metadata(*current[0].object, NativeShaderParameter, info);
                }
            }
            else if (status == FVM_NOT_FOUND)
            {
                status = FVM_OK;
            }
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See shader_value.hpp. / См. shader_value.hpp. */
FVM_Result shader_data_create(FVM_Context *context, const FVM_Value &source, FVM_Value &out)
{
    const ByteArray *bytes = byte_array(context, source);
    if (!bytes)
    {
        return raise_error(context, NativeTypeError, "ShaderData requires a ByteArray", FVM_AVM2_COERCION_ERROR);
    }
    const unsigned int encoding = bytes->encoding;
    FVM_ExecutionWorkScope work(context);
    Bytes snapshot;
    FVM_Result status = FVM_OK;
    bool invalid_size;
    {
        ByteArrayReadAccess access(*bytes);
        const size_t size = std::min(access.data().size(), bytes->read_end);
        invalid_size = !size || size > FVM_PBJ_MAX_BYTES;
        if (!invalid_size)
        {
            status = snapshot_byte_range(access, work, 0, size, byte_array_limit(context), snapshot);
        }
    }
    if (invalid_size)
    {
        return raise_error(context, NativeArgumentError, "Invalid PBJ size", 2004);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    Program program;
    FVM_PbjOpenIssue issue = FVM_PBJ_OPEN_OTHER;
    if (status == FVM_OK)
    {
        status = fvm_pbj_open_diagnostic_poll(snapshot.begin(), snapshot.size(), &program.value, 0, &issue,
            fvm_pbj_owner_prepare, &work);
    }
    if (status == FVM_INVALID_ARGUMENT || status == FVM_UNSUPPORTED)
    {
        if (issue == FVM_PBJ_OPEN_TRUNCATED)
        {
            return raise_error(context, NativeEOFError, "End of PBJ bytecode", FVM_AVM2_BYTES_EOF);
        }
        return raise_error(context, NativeArgumentError, "Invalid or unsupported PBJ", 2004);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    /* EN: A structurally complete directory need not declare an output,
     * but historical ShaderData requires one. Use the same typed C API.
     * RU: Структурный каталог может не объявлять выход, но исторический
     * ShaderData требует его. Используем тот же типизированный C API. */
    FVM_PbjParameterInfo result_param;
    status = fvm_pbj_last_output(program.value, &result_param);
    if (status == FVM_NOT_FOUND)
    {
        return raise_error(context, NativeArgumentError, "PBJ has no output declaration", 2004);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_pbj_validate_control_banks(program.value);
    if (status != FVM_OK)
    {
        return raise_error(context, NativeArgumentError, "Invalid PBJ control operand bank", 2004);
    }
    FVM_Value data;
    status = new_library_value(context, NativeShaderData, data);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, data.object);
    status = global_metadata(*data.object, program.value, work);
    if (status == FVM_OK)
    {
        status = parameters(*data.object, program.value, work);
    }
    if (status == FVM_INVALID_ARGUMENT || status == FVM_UNSUPPORTED)
    {
        return raise_error(context, NativeArgumentError, "Unsupported PBJ metadata value", 2004);
    }
    if (status != FVM_OK)
    {
        return status;
    }

    /* EN: Retain an immutable private copy for future execution; original
     * ByteArray position, endian and bytes remain untouched.
     * RU: Сохранить закрытую неизменяемую копию для будущего исполнения;
     * позиция, порядок байтов и данные исходного ByteArray не изменяются. */
    FVM_Value copy;
    status = new_byte_array(context, encoding, copy);
    if (status == FVM_OK)
    {
        data.object->indexed[LibraryFirst] = copy;
        ByteArray *saved = local_byte_array(context, copy);
        saved->data.swap(snapshot);
        out = data;
    }
    return status;
}
}
