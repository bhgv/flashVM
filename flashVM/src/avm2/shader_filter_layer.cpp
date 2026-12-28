/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-side ShaderFilter layer capture and descriptor reconstruction.
 * RU: Снятие слоя ShaderFilter и восстановление дескриптора у владельца.
 */
#include "shader_filter_layer.hpp"
#include "shader_filter_layer_restore.hpp"
#include "../core/pbj_work.hpp"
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
     * code and work are borrowed until return; success owns decoder and plan.
     * RU: Разобрать bytes и допустить тот же профиль, что у рендера.
     * code и work заимствованы до возврата; при успехе план и декодер во владении. */
    FVM_Result open(const Bytes &code, FVM_ExecutionWorkScope &work)
    {
        FVM_Result status = fvm_pbj_open_diagnostic_poll(code.begin(), code.size(), &program, 0, 0,
            fvm_pbj_owner_prepare, &work);
        if (status == FVM_OK)
        {
            status = fvm_pbj_number_plan_create_profile_poll(program,
                FVM_PBJ_NUMBER_SAMPLED | FVM_PBJ_NUMBER_ZERO_OUTPUT, &value, &info, fvm_pbj_owner_prepare, &work);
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
    const ByteArray *bytes = local_byte_array(context, load_slot(data.object, LibraryFirst));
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
        status = plan.open(bytes->data, work);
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
        status = plan.open(spec.shader_code, work);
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
        status = restore_uniforms(*data.object, plan.program, spec, work);
        if (status == FVM_OK)
        {
            status = restore_textures(*data.object, plan.program, spec, work);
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
