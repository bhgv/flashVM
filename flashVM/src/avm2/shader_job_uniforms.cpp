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

#define FVM_SHADER_UNIFORM_SIGNED16_MIN (-32768.0) /* EN: Conservative script input minimum; RU: минимум входа AS3. */
#define FVM_SHADER_UNIFORM_SIGNED16_MAX 32767.0    /* EN: Conservative script input maximum; RU: максимум входа AS3. */


/* EN: Read a numeric cell, truncating an in-range integer/bool toward zero
 * as observed in the Player traces. No conversion of other managed types;
 * out-of-range and nonfinite numbers still fail. The C API stays exact.
 * RU: Прочитать числовую ячейку, усечь int/bool внутри диапазона к нулю
 * согласно трассам Player. Без приведения других управляемых типов;
 * числа вне диапазона и неконечные отвергаются. C API остаётся точным.
 */
bool finite_cell(const FVM_Value &value, bool integer, double &out)
{
    if (value.type != FVM_VALUE_NUMBER)
    {
        return false;
    }
    if (integer)
    {
        if (!(value.number >= FVM_SHADER_UNIFORM_SIGNED16_MIN &&
            value.number <= FVM_SHADER_UNIFORM_SIGNED16_MAX))
        {
            return false;
        }
    }
    else if (!(value.number >= -FLT_MAX && value.number <= FLT_MAX))
    {
        return false;
    }
    out = integer ? static_cast<double>(static_cast<long>(value.number)) : value.number;
    return true;
}


/* EN: Recover original default metadata for param from program into count
 * cells, or zero when absent. Charge work per visited record. Preserve raw
 * int/bool metadata without float conversion; errors abort the current job.
 * RU: Получить исходные метаданные param из program в count ячеек,
 * при отсутствии — нули. Учитывать работу по каждой просмотренной записи.
 * Сохранять сырые int/bool без float-преобразования; ошибки прерывают задание. */
FVM_Result default_cells(const FVM_Pbj *program, const FVM_PbjParameterInfo &param,
                         FVM_ExecutionWorkScope &work, double *cells, size_t count)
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
            if (param.integer_bank)
            {
                cells[j] = static_cast<double>(info.value.integers[j]);
            }
            else
            {
                double number = 0;
                status = fvm_pbj_binary32_number(info.value.float_bits[j], &number);
                if (status != FVM_OK || !finite_cell(fvm_movieclip_storage::number(number), false, cells[j]))
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
        }
    }
    return FVM_OK;
}


/* EN: Read the declared width from the current managed data. Missing/replaced
 * descriptors use wire defaults; holes and short arrays supply zero. An
 * excess array tail is never inspected. Failure leaves the target unpublished.
 * RU: Прочитать объявленную ширину из текущих управляемых данных. Для
 * отсутствующего/заменённого дескриптора — исходные метаданные; пропуски и
 * короткие массивы дополняются нулём. Лишний хвост не читается. При ошибке
 * целевой результат не публикуется. */
FVM_Result parameter_cells(FVM_Object &data, const FVM_Pbj *program,
                           const FVM_PbjParameterInfo &param, FVM_ExecutionWorkScope &work,
                           double *cells, size_t count)
{
    FVM_Value key;
    FVM_Result status = fvm_value_string_bytes(&key,
        reinterpret_cast<const char *>(param.name), param.name_size);
    FVM_Value descriptor;
    if (status == FVM_OK)
    {
        status = read_dynamic(&data, key, descriptor);
    }
    if (status == FVM_NOT_FOUND ||
        (status == FVM_OK && library_value_id(data.owner, descriptor) != NativeShaderParameter))
    {
        return default_cells(program, param, work, cells, count);
    }
    if (status != FVM_OK)
    {
        return status;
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
    if (status != FVM_OK)
    {
        return status;
    }
    if (length < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < count; ++i)
    {
        cells[i] = 0.0;
        if (i >= static_cast<size_t>(length))
        {
            continue;
        }
        const Slots::const_iterator cell = value.object->indexed.find(static_cast<unsigned long>(i));
        if (cell != value.object->indexed.end() &&
            !finite_cell(cell->second, param.integer_bank != 0, cells[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


}


/* EN: Width of numeric input declared by ShaderData; zero means unsupported.
 * RU: Ширина числового входа ShaderData; ноль означает отсутствие поддержки. */
size_t shader_uniform_width(FVM_PbjType type)
{
    if (type >= FVM_PBJ_TYPE_FLOAT && type <= FVM_PBJ_TYPE_FLOAT4)
    {
        return static_cast<size_t>(type);
    }
    if (type >= FVM_PBJ_TYPE_MATRIX2X2 && type <= FVM_PBJ_TYPE_MATRIX4X4)
    {
        const size_t side = static_cast<size_t>(type) - 3U;
        return side * side;
    }
    if (type >= FVM_PBJ_TYPE_INT && type <= FVM_PBJ_TYPE_INT4)
    {
        return static_cast<size_t>(type) - FVM_PBJ_TYPE_INT + 1U;
    }
    if (type >= FVM_PBJ_TYPE_BOOL && type <= FVM_PBJ_TYPE_BOOL4)
    {
        return static_cast<size_t>(type) - FVM_PBJ_TYPE_BOOL + 1U;
    }
    return 0;
}


/* EN: Flatten declared inputs in the exact order used by the shared plan.
 * RU: Развернуть входные объявления в точном порядке общего плана. */
FVM_Result gather_shader_uniforms(FVM_Object &data, const FVM_Pbj *program,
    const FVM_PbjFloatInfo &info, FVM_ExecutionWorkScope &work,
    FVM_PbjFloatGrid &grid, double *cells)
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
        const size_t count = shader_uniform_width(param.type);
        if (param.kind != FVM_PBJ_PARAMETER_INPUT || count == 0)
        {
            return FVM_UNSUPPORTED;
        }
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
