/* Copyright (c) 2026 bhgv
 * [GC:] EN: Reconstruct ShaderFilter's independent managed descriptor inputs.
 * RU: Восстановить независимые управляемые входы дескриптора ShaderFilter.
 */
#include "shader_filter_layer_restore.hpp"
#include "shader_job_uniforms.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/pbj_info.h"
#include <cstring>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Set the fresh descriptor's parameter Array from effective cells.
 * data and param are borrowed, cells contains count doubles; no script callback.
 * RU: Установить массив нового дескриптора из эффективных ячеек.
 * data и param заимствованы, cells — count чисел; без вызова скрипта. */
static FVM_Result restore_parameter(FVM_Object &data, const FVM_PbjParameterInfo &param,
    const double *cells, size_t count)
{
    FVM_Context *context = data.owner;
    fvm_detail::vector<FVM_Value> roots(2);
    FVM_ValueVectorRootScope scope(context, roots);
    FVM_Result status = fvm_native_result(context, fvm_value_string_bytes(&roots[0],
        reinterpret_cast<const char *>(param.name), param.name_size), &roots[0]);
    if (status == FVM_OK)
    {
        status = read_dynamic(&data, roots[0], roots[1]);
    }
    if (status != FVM_OK || library_value_id(context, roots[1]) != NativeShaderParameter)
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    FVM_Object *array = 0;
    status = fvm_array_create_like(context, 0, static_cast<unsigned long>(count), &array, true);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, array);
    for (size_t i = 0; status == FVM_OK && i < count; ++i)
    {
        status = fvm_array_store_own(context, array, static_cast<unsigned long>(i), number(cells[i]));
    }
    if (status == FVM_OK)
    {
        roots[1].object->indexed[LibraryThird] = object(array);
    }
    return status;
}


/* [GC:] EN: Recover the public uniform arrays in wire order, skipping the
 * implicit output coordinate and texture. The new data belongs to the caller.
 * RU: Восстановить публичные массивы параметров в порядке формата, пропуская
 * неявные выходные координаты и текстуру. Новые данные у вызывающего. */
FVM_Result restore_uniforms(FVM_Object &data, const FVM_Pbj *program,
    const FVM_DisplayFilter &spec, FVM_ExecutionWorkScope &work)
{
    size_t offset = 0;
    size_t coordinate = FVM_PBJ_GRID_NO_COORDINATE;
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
        if (param.kind != FVM_PBJ_PARAMETER_INPUT)
        {
            continue;
        }
        const size_t count = shader_uniform_width(param.type);
        if (!count || offset > spec.shader_input.size() || count > spec.shader_input.size() - offset)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (param.name_size == 9U && std::memcmp(param.name, "_OutCoord", 9U) == 0)
        {
            if (count != 2 || coordinate != FVM_PBJ_GRID_NO_COORDINATE)
            {
                return FVM_INVALID_ARGUMENT;
            }
            coordinate = offset;
        }
        else
        {
            status = restore_parameter(data, param, spec.shader_input.begin() + offset, count);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        offset += count;
    }
    return offset == spec.shader_input.size() && coordinate == spec.shader_coordinate ?
        FVM_OK : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN: Recreate an independently editable LE ByteArray and dimensions
 * in a new ShaderInput. Caller owns the descriptor; no original input identity.
 * RU: Воссоздать независимо редактируемый LE ByteArray и размеры в новом
 * ShaderInput. Дескриптор у вызывающего; без исходной идентичности входа. */
static FVM_Result restore_texture(FVM_Object &data, const FVM_PbjParameterInfo &param,
    const FVM_DisplayShaderTexture &texture, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = data.owner;
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Result status = fvm_native_result(context, fvm_value_string_bytes(&values[0],
        reinterpret_cast<const char *>(param.name), param.name_size), &values[0]);
    if (status == FVM_OK)
    {
        status = read_dynamic(&data, values[0], values[1]);
    }
    if (status != FVM_OK || library_value_id(context, values[1]) != NativeShaderInput ||
        param.texture_channels != texture.channels || sizeof(float) != 4)
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    status = new_byte_array(context, 3, values[2]);
    if (status != FVM_OK)
    {
        return status;
    }
    ByteArray *bytes = byte_array(context, values[2]);
    status = resize_amf_bytes(work, bytes->data, texture.cells.size() * 4U, byte_array_limit(context));
    if (status != FVM_OK)
    {
        return status;
    }
    bytes->little = true;
    for (size_t i = 0; i < texture.cells.size(); ++i)
    {
        status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        uint32_t word = 0;
        std::memcpy(&word, &texture.cells[i], 4U);
        write_byte_word(bytes->data.begin() + i * 4U, 4U, true, word);
    }
    values[1].object->indexed[LibraryThird] = number(static_cast<double>(texture.width));
    values[1].object->indexed[LibraryFourth] = number(static_cast<double>(texture.height));
    values[1].object->indexed[LibraryFifth] = values[2];
    return FVM_OK;
}


/* [GC:] EN: Validate all bindings against the wire declarations, skipping the
 * unbound primary input. A malformed portable record cannot publish a getter.
 * RU: Проверить все привязки по объявлениям, пропуская основной вход без
 * привязки. Некорректная переносимая запись не публикует getter. */
FVM_Result restore_textures(FVM_Object &data, const FVM_Pbj *program,
    const FVM_DisplayFilter &spec, FVM_ExecutionWorkScope &work)
{
    const FVM_DisplayShaderTexture *bindings[256] = {};
    for (size_t i = 0; i < spec.shader_textures.size(); ++i)
    {
        const FVM_DisplayShaderTexture &texture = spec.shader_textures[i];
        if (texture.index >= 256 || bindings[texture.index] || texture.index == spec.shader_source)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bindings[texture.index] = &texture;
    }
    size_t restored = 0;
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
        if (param.kind != FVM_PBJ_PARAMETER_TEXTURE || param.texture_index == spec.shader_source)
        {
            continue;
        }
        if (param.texture_index >= 256 || !bindings[param.texture_index])
        {
            return FVM_INVALID_ARGUMENT;
        }
        status = restore_texture(data, param, *bindings[param.texture_index], work);
        if (status != FVM_OK)
        {
            return status;
        }
        ++restored;
    }
    return restored == spec.shader_textures.size() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


}
