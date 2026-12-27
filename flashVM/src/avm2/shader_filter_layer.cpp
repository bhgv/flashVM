/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-side ShaderFilter layer capture and descriptor reconstruction.
 * RU: Снятие слоя ShaderFilter и восстановление дескриптора у владельца.
 */
#include "shader_filter_layer.hpp"
#include "shader_filter.hpp"
#include "shader_value.hpp"
#include "shader_job_uniforms.hpp"
#include "shader_job_texture.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/clip_shader_state.hpp"
#include "flashvm/pbj_number_plan.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Own the wire decoder and immutable numerical plan during conversion.
 * RU: Владеть декодером формата и неизменяемым числовым планом при преобразовании. */
struct Plan
{
    FVM_Pbj *program;         /* EN: Decoder. / RU: Декодер. */
    FVM_PbjFloatPlan *value;  /* EN: Compiled plan. / RU: Скомпилированный план. */
    FVM_PbjFloatInfo info;    /* EN: Arity after open. / RU: Арность после open. */


    /* EN: Initialize an unopened conversion. / RU: Инициализировать закрытый план. */
    Plan() : program(0), value(0), info()
    {
    }


    /* EN: Release owned allocations on all exits. / RU: Освободить память при любом выходе. */
    ~Plan()
    {
        fvm_pbj_float_plan_destroy(value);
        fvm_pbj_close(program);
    }


    /* EN: Decode bytes and admit the same profile as the isolated renderer.
     * code is borrowed until return; success owns the decoder and compiled plan.
     * RU: Разобрать bytes и допустить тот же профиль, что у рендера.
     * code заимствован до возврата; при успехе план и декодер во владении. */
    FVM_Result open(const Bytes &code)
    {
        FVM_Result status = fvm_pbj_open(code.begin(), code.size(), &program, 0);
        if (status == FVM_OK)
        {
            status = fvm_pbj_number_plan_create_profile(program,
                FVM_PBJ_NUMBER_SAMPLED | FVM_PBJ_NUMBER_ZERO_OUTPUT, &value, &info);
        }
        return status;
    }

  private:
    Plan(const Plan &);
    Plan &operator=(const Plan &);
};


/* EN: The first declared texture, not the lowest wire index, is the RGBA
 * isolated source. Additional declared inputs are independent snapshots.
 * RU: Первая объявленная текстура, а не минимальный индекс, — отдельный
 * RGBA-источник. Остальные объявленные входы — независимые снимки. */
FVM_Result primary(const Plan &plan, FVM_ExecutionWorkScope &work, unsigned int &source)
{
    if (plan.info.output_count < 3 || plan.info.output_count > 4)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t records = fvm_pbj_record_count(plan.program);
    for (size_t i = 0; i < records; ++i)
    {
        FVM_Result status = work.step();
        FVM_PbjParameterInfo param;
        if (status == FVM_OK)
        {
            status = fvm_pbj_parameter_info(plan.program, i, &param);
        }
        if (status == FVM_NOT_FOUND)
        {
            continue;
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (param.kind == FVM_PBJ_PARAMETER_TEXTURE)
        {
            if (param.texture_channels != 4 ||
                fvm_pbj_float_texture_channels(plan.value, param.texture_index) != 4)
            {
                return FVM_UNSUPPORTED;
            }
            source = param.texture_index;
            return FVM_OK;
        }
    }
    return FVM_UNSUPPORTED;
}


/* [GC:] EN: Reuse ShaderJob's typed input snapshot adapter, excluding the
 * isolated source. Limit the entire encoded shader payload before allocation.
 * RU: Использовать адаптер снимков типизированных входов ShaderJob, исключив
 * отдельный источник. Ограничить всю кодируемую нагрузку до выделения. */
FVM_Result capture_textures(FVM_Object &data, const Plan &plan, FVM_ExecutionWorkScope &work,
    FVM_DisplayFilter &spec)
{
    size_t used = 0;
    if (!fvm_clip_shader_admit(spec, used))
    {
        return FVM_OUT_OF_MEMORY;
    }
    size_t remaining = FVM_FILTER_MAX_LIST_BYTES - used;
    const size_t records = fvm_pbj_record_count(plan.program);
    for (size_t i = 0; i < records; ++i)
    {
        FVM_Result status = work.step();
        FVM_PbjParameterInfo param;
        if (status == FVM_OK)
        {
            status = fvm_pbj_parameter_info(plan.program, i, &param);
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
        if (remaining < FVM_FILTER_TEXTURE_HEADER_BYTES)
        {
            return FVM_OUT_OF_MEMORY;
        }
        remaining -= FVM_FILTER_TEXTURE_HEADER_BYTES;
        FVM_DisplayShaderTexture texture;
        FVM_PbjTextureView view;
        status = capture_shader_texture(data, param, work, remaining, texture.cells, view);
        if (status != FVM_OK)
        {
            return status;
        }
        texture.index = param.texture_index;
        texture.width = view.width;
        texture.height = view.height;
        texture.channels = view.channels;
        spec.shader_textures.push_back(texture);
    }
    return FVM_OK;
}


/* [GC:] EN: Set the fresh descriptor's parameter Array from effective cells.
 * data and param are borrowed, cells contains count doubles; no script callback.
 * RU: Установить массив нового дескриптора из эффективных ячеек.
 * data и param заимствованы, cells — count чисел; без вызова скрипта. */
FVM_Result restore_parameter(FVM_Object &data, const FVM_PbjParameterInfo &param,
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
FVM_Result restore_uniforms(FVM_Object &data, const Plan &plan,
    const FVM_DisplayFilter &spec, FVM_ExecutionWorkScope &work)
{
    size_t offset = 0;
    size_t coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    const size_t records = fvm_pbj_record_count(plan.program);
    for (size_t i = 0; i < records; ++i)
    {
        FVM_Result status = work.step();
        FVM_PbjParameterInfo param;
        if (status == FVM_OK)
        {
            status = fvm_pbj_parameter_info(plan.program, i, &param);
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
FVM_Result restore_texture(FVM_Object &data, const FVM_PbjParameterInfo &param,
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
FVM_Result restore_textures(FVM_Object &data, const Plan &plan,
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
    const size_t records = fvm_pbj_record_count(plan.program);
    for (size_t i = 0; i < records; ++i)
    {
        FVM_Result status = work.step();
        FVM_PbjParameterInfo param;
        if (status == FVM_OK)
        {
            status = fvm_pbj_parameter_info(plan.program, i, &param);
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


/* [GC:] EN: Convert shader admission errors, while preserving engine failures.
 * RU: Преобразовать ошибки допуска, сохраняя ошибки исполнения движка. */
FVM_Result admission_error(FVM_Context *context, FVM_Result status)
{
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeArgumentError, "Invalid display ShaderFilter", 2004);
    }
    if (status == FVM_UNSUPPORTED)
    {
        return raise_error(context, NativeIllegalOperationError, "ShaderFilter outside finite layer profile",
            FVM_AVM2_UNIMPLEMENTED_METHOD_ERROR);
    }
    return status;
}
}


/* [GC:] EN/RU: See shader_filter_layer.hpp. / См. shader_filter_layer.hpp. */
FVM_Result read_shader_layer(FVM_Context *context, FVM_Object *filter, FVM_DisplayFilter &out)
{
    if (library_value_id(context, object(filter)) != NativeShaderFilter)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Value shader = load_slot(filter, LibrarySixth);
    if (library_value_id(context, shader) != NativeShader)
    {
        return admission_error(context, FVM_INVALID_ARGUMENT);
    }
    const FVM_Value data = load_slot(shader.object, LibraryFirst);
    if (library_value_id(context, data) != NativeShaderData)
    {
        return admission_error(context, FVM_INVALID_ARGUMENT);
    }
    const ByteArray *bytes = byte_array(context, load_slot(data.object, LibraryFirst));
    if (!bytes || bytes->data.empty())
    {
        return admission_error(context, FVM_INVALID_ARGUMENT);
    }
    if (bytes->data.size() > FVM_FILTER_MAX_LIST_BYTES)
    {
        return admission_error(context, FVM_UNSUPPORTED);
    }
    FVM_ExecutionWorkScope work(context);
    Plan plan;
    FVM_Result status = charge_byte_array(work, bytes->data.size());
    if (status == FVM_OK)
    {
        status = plan.open(bytes->data);
    }
    if (status == FVM_OK)
    {
        status = primary(plan, work, out.shader_source);
    }
    FVM_PbjFloatGrid grid = {};
    grid.coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    if (status == FVM_OK)
    {
        out.shader_input.resize(plan.info.input_count);
        status = gather_shader_uniforms(*data.object, plan.program, plan.info, work, grid, out.shader_input.begin());
    }
    if (status == FVM_OK)
    {
        out.kind = FVM_FILTER_SHADER;
        out.shader_coordinate = grid.coordinate;
        out.shader_code = bytes->data;
        shader_filter_extensions(*filter, out.shader_extensions);
        status = capture_textures(*data.object, plan, work, out);
    }
    return admission_error(context, status);
}


/* [GC:] EN/RU: See shader_filter_layer.hpp. / См. shader_filter_layer.hpp. */
FVM_Result make_shader_layer(FVM_Context *context, const FVM_DisplayFilter &spec, FVM_Object **out)
{
    size_t used = 0;
    if (!fvm_clip_shader_admit(spec, used))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    Plan plan;
    FVM_Result status = charge_byte_array(work, spec.shader_code.size());
    if (status == FVM_OK)
    {
        status = plan.open(spec.shader_code);
    }
    unsigned int source = 0;
    if (status == FVM_OK)
    {
        status = primary(plan, work, source);
    }
    if (status != FVM_OK || plan.info.input_count != spec.shader_input.size() || source != spec.shader_source)
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    status = new_byte_array(context, 3, values[0]);
    if (status != FVM_OK)
    {
        return status;
    }
    ByteArray *bytes = byte_array(context, values[0]);
    status = resize_amf_bytes(work, bytes->data, spec.shader_code.size(), byte_array_limit(context));
    if (status == FVM_OK)
    {
        std::memcpy(bytes->data.begin(), spec.shader_code.begin(), spec.shader_code.size());
        status = construct_shader_value(context, NativeShader, 1, &values[0], values[1]);
    }
    if (status == FVM_OK)
    {
        const FVM_Value data = load_slot(values[1].object, LibraryFirst);
        status = restore_uniforms(*data.object, plan, spec, work);
        if (status == FVM_OK)
        {
            status = restore_textures(*data.object, plan, spec, work);
        }
    }
    if (status == FVM_OK)
    {
        status = construct_shader_filter(context, 1, &values[1], values[2]);
    }
    if (status == FVM_OK)
    {
        FVM_Object *filter = values[2].object;
        filter->indexed[LibrarySecond] = number(spec.shader_extensions.left);
        filter->indexed[LibraryThird] = number(spec.shader_extensions.top);
        filter->indexed[LibraryFourth] = number(spec.shader_extensions.right);
        filter->indexed[LibraryFifth] = number(spec.shader_extensions.bottom);
        *out = filter;
    }
    return status;
}
}
