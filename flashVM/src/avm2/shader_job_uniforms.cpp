/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve uniform arrays and original wire defaults without user callbacks.
 * RU: Разрешить массивы параметров и исходные значения без вызовов пользователя.
 */
#include "shader_job_uniforms.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../standard/array_generic.hpp"
#include "flashvm/pbj_info.h"
#include <cfloat>
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN/RU: Numeric parameter helpers / Помощники числовых параметров. */
/* EN: Convert a finite Number to a finite float without invoking user code.
 * RU: Преобразовать конечный Number в конечный float без пользовательского кода. */
bool finite_cell(const FVM_Value &value, float &out)
{
    if (value.type != FVM_VALUE_NUMBER || !(value.number >= -FLT_MAX && value.number <= FLT_MAX))
    {
        return false;
    }
    out = static_cast<float>(value.number);
    return true;
}


/* EN: Recover the original default metadata when value is null, otherwise
 * default to zero. The plan has already admitted only float vector/matrix input declarations.
 * RU: При null в value извлечь исходное defaultValue, иначе нули.
 * План уже допустил только объявления float-векторов и матриц. */
FVM_Result default_cells(const FVM_Pbj *program, const FVM_PbjParameterInfo &param,
                         FVM_ExecutionWorkScope &work, float *cells, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        cells[i] = 0.0f;
    }
    const size_t records = fvm_pbj_record_count(program);
    for (size_t i = param.record_index + 1; i < records; ++i)
    {
        FVM_Result status = work.step();
        FVM_PbjRecord record;
        if (status == FVM_OK)
        {
            status = fvm_pbj_record(program, i, &record);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (record.opcode == FVM_PBJ_OP_PARAMETER || record.opcode == FVM_PBJ_OP_TEXTURE)
        {
            break;
        }
        if (record.owner_record != param.record_index || record.name_size != 12U ||
            std::memcmp(record.name, "defaultValue", 12U) != 0)
        {
            continue;
        }
        FVM_PbjMetadataInfo info;
        status = fvm_pbj_metadata_info(program, i, &info);
        if (status != FVM_OK || info.type != param.type || info.cell_count != count)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (size_t j = 0; j < count; ++j)
        {
            double number = 0;
            status = fvm_pbj_binary32_number(info.value.float_bits[j], &number);
            if (status != FVM_OK || !finite_cell(fvm_movieclip_storage::number(number), cells[j]))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    return FVM_OK;
}


/* EN: Read a dense numeric parameter array from the current managed data.
 * RU: Прочитать плотный числовой массив параметра из текущих управляемых данных. */
FVM_Result parameter_cells(FVM_Object &data, const FVM_Pbj *program,
                           const FVM_PbjParameterInfo &param, FVM_ExecutionWorkScope &work,
                           float *cells, size_t count)
{
    FVM_Value key;
    FVM_Result status = fvm_value_string_bytes(&key,
        reinterpret_cast<const char *>(param.name), param.name_size);
    FVM_Value descriptor;
    if (status == FVM_OK)
    {
        status = read_dynamic(&data, key, descriptor);
    }
    if (status != FVM_OK || library_value_id(data.owner, descriptor) != NativeShaderParameter)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value value = load_slot(descriptor.object, LibraryThird);
    if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        return default_cells(program, param, work, cells, count);
    }
    if (value.type != FVM_VALUE_OBJECT || !value.object ||
        value.object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    long length = 0;
    status = fvm_array_legacy_length(data.owner, value.object, &length);
    if (status != FVM_OK || length < 0 || static_cast<size_t>(length) != count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (!finite_cell(load_slot(value.object, static_cast<unsigned long>(i)), cells[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


}


/* EN: Flatten declared inputs in the exact order used by the shared plan.
 * RU: Развернуть входные объявления в точном порядке общего плана. */
FVM_Result gather_shader_uniforms(FVM_Object &data, const FVM_Pbj *program,
    const FVM_PbjFloatInfo &info, FVM_ExecutionWorkScope &work,
    FVM_PbjFloatGrid &grid, float *cells)
{
    size_t offset = 0;
    const size_t records = fvm_pbj_record_count(program);
    for (size_t i = 0; i < records; ++i)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_PbjParameterInfo param;
        status = fvm_pbj_parameter_info(program, i, &param);
        if (status == FVM_NOT_FOUND)
        {
            continue;
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (param.kind == FVM_PBJ_PARAMETER_OUTPUT || param.kind == FVM_PBJ_PARAMETER_TEXTURE)
        {
            continue;
        }
        if (param.kind != FVM_PBJ_PARAMETER_INPUT || param.type < FVM_PBJ_TYPE_FLOAT ||
            param.type > FVM_PBJ_TYPE_MATRIX4X4)
        {
            return FVM_UNSUPPORTED;
        }
        const size_t side = param.type >= FVM_PBJ_TYPE_MATRIX2X2 ?
            static_cast<size_t>(param.type) - 3U : 0U;
        const size_t count = side != 0 ? side * side : static_cast<size_t>(param.type);
        if (offset > info.input_count || count > info.input_count - offset)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const bool coordinate = param.name_size == 9U && std::memcmp(param.name, "_OutCoord", 9U) == 0;
        if (coordinate)
        {
            if (param.type != FVM_PBJ_TYPE_FLOAT2 || grid.coordinate != FVM_PBJ_GRID_NO_COORDINATE)
            {
                return FVM_UNSUPPORTED;
            }
            grid.coordinate = offset;
            cells[offset] = 0.0f;
            cells[offset + 1] = 0.0f;
        }
        else
        {
            status = parameter_cells(data, program, param, work, cells + offset, count);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        offset += count;
    }
    return offset == info.input_count ? FVM_OK : FVM_INVALID_ARGUMENT;
}


}
