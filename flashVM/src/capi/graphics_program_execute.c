/* Copyright (c) 2026 bhgv
 * EN: Native program execution with borrowed banks and ABI-safe result conversion.
 * RU: Исполнение нативных программ с заимствованными банками и безопасным ABI.
 */
#include "graphics_program_private.h"
#include <string.h>


/* EN: Borrow the chosen immutable plan from a live token until return.
 * RU: Заимствовать выбранный неизменный план живого токена до возврата. */
static FVM_Result select_plan(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    FVM_GraphicsShaderStage stage, const AgalPlan **out)
{
    DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    const GraphicsProgram *program;
    if (!entry || (stage != FVM_GRAPHICS_SHADER_VERTEX && stage != FVM_GRAPHICS_SHADER_FRAGMENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    program = (const GraphicsProgram *)entry->local;
    if (!program->ready)
    {
        return FVM_ERROR;
    }
    *out = stage == FVM_GRAPHICS_SHADER_VERTEX ? &program->vertex : &program->fragment;
    return FVM_OK;
}


/* EN: Does this validated stage use any varying outside the old records?
 * Check all possible writes (not just definitely written lanes).
 * RU: Использует ли стадия varying вне старых записей? Проверять все
 * возможные записи, а не только гарантированные. */
static int legacy_admits(const AgalPlan *plan)
{
    unsigned int i;
    for (i = FVM_GRAPHICS_AGAL_VARYINGS; i < FVM_GRAPHICS_AGAL2_VARYINGS; ++i)
    {
        if (plan->reads[i] || plan->may_write[i])
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Copy successful full result to a previously checked legacy record.
 * RU: Копировать успешный полный результат в проверенную прежнюю запись. */
static void legacy_result(const FVM_GraphicsShaderOutputs2 *full, FVM_GraphicsShaderOutputs *out)
{
    memset(out, 0, sizeof(*out));
    out->struct_size = sizeof(*out);
    out->discarded = full->discarded;
    memcpy(out->output, full->output, sizeof(out->output));
    memcpy(out->varyings, full->varyings, sizeof(out->varyings));
}


/* EN: Borrow the old attribute/varying arrays and selected constant bank.
 * Refuse high varying use before touching caller data or provider slots.
 * RU: Заимствовать старые массивы атрибутов/varying и выбранный банк.
 * Отклонить высокий varying до чтения данных и вызовов провайдера. */
static FVM_Result run_legacy(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, const float (*bank)[4], unsigned int bank_count,
    FVM_GraphicsShaderOutputs *out)
{
    const AgalPlan *plan;
    AgalInvocation view;
    FVM_GraphicsShaderOutputs2 full;
    FVM_Result result;
    if (!inputs || inputs->struct_size != sizeof(*inputs) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = select_plan(device, handle, stage, &plan);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!legacy_admits(plan))
    {
        return FVM_INVALID_ARGUMENT;
    }
    view.attributes = inputs->attributes;
    view.constants = bank ? bank : inputs->constants;
    view.varyings = inputs->varyings;
    result = fvm_agal_evaluate_samples(device, plan, &view, bank_count, FVM_FRAGMENT_CENTER,
        device->bound_program == handle.token, &full, NULL, NULL);
    if (result == FVM_OK)
    {
        legacy_result(&full, out);
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_run(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out)
{
    return run_legacy(device, handle, stage, inputs, NULL, FVM_GRAPHICS_AGAL_CONSTANTS, out);
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_run_extended(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, const FVM_GraphicsShaderConstantBank *bank,
    FVM_GraphicsShaderOutputs *out)
{
    if (!bank || bank->struct_size != sizeof(*bank))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return run_legacy(device, handle, stage, inputs, bank->rows, FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS, out);
}


/* EN: Select the live bound stage's device-owned constant storage.
 * Caller has already validated binding and stage; pointers are borrowed.
 * RU: Выбрать банк констант живой привязанной стадии. Привязка и стадия
 * уже проверены вызывающим; указатель заимствован. */
static const float (*bound_constants(const FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, unsigned int *count))[4]
{
    if (stage == FVM_GRAPHICS_SHADER_VERTEX)
    {
        *count = FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS;
        return device->vertex_constants;
    }
    *count = FVM_GRAPHICS_AGAL2_FRAGMENT_CONSTANTS;
    return device->fragment_constants;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_run_bound(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs,
    FVM_GraphicsShaderOutputs *out)
{
    FVM_GraphicsHandle handle;
    unsigned int count;
    const float (*bank)[4];
    FVM_Result result;
    if (!inputs || inputs->struct_size != sizeof(*inputs) ||
        !out || out->struct_size != sizeof(*out) ||
        (stage != FVM_GRAPHICS_SHADER_VERTEX && stage != FVM_GRAPHICS_SHADER_FRAGMENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_program_get_bound(device, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    bank = bound_constants(device, stage, &count);
    return run_legacy(device, handle, stage, inputs, bank, count, out);
}


/* EN: Select the full explicit or bound constant array after validation;
 * no old-record adaptation is needed.
 * RU: Выбрать полный явный или привязанный банк после проверки;
 * адаптация старых записей не нужна. */
static FVM_Result run_full(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs2 *inputs,
    int use_bound_bank, FVM_GraphicsShaderOutputs2 *out)
{
    const AgalPlan *plan;
    AgalInvocation view;
    unsigned int count = FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS;
    FVM_Result result;
    if (!inputs || inputs->struct_size != sizeof(*inputs) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = select_plan(device, handle, stage, &plan);
    if (result != FVM_OK)
    {
        return result;
    }
    view.attributes = inputs->attributes;
    view.varyings = inputs->varyings;
    view.constants = use_bound_bank ? bound_constants(device, stage, &count) : inputs->constants;
    return fvm_agal_evaluate_samples(device, plan, &view, count, FVM_FRAGMENT_CENTER,
        device->bound_program == handle.token, out, NULL, NULL);
}


/* EN/RU: Contract/Договор — graphics_program2.h. */
FVM_API FVM_Result fvm_graphics_program_run2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs2 *inputs, FVM_GraphicsShaderOutputs2 *out)
{
    return run_full(device, handle, stage, inputs, 0, out);
}


/* EN/RU: Contract/Договор — graphics_program2.h. */
FVM_API FVM_Result fvm_graphics_program_run_bound2(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs2 *inputs,
    FVM_GraphicsShaderOutputs2 *out)
{
    FVM_GraphicsHandle handle;
    FVM_Result result;
    if (!inputs || inputs->struct_size != sizeof(*inputs) || !out || out->struct_size != sizeof(*out) ||
        (stage != FVM_GRAPHICS_SHADER_VERTEX && stage != FVM_GRAPHICS_SHADER_FRAGMENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_program_get_bound(device, &handle);
    return result == FVM_OK ? run_full(device, handle, stage, inputs, 1, out) : result;
}


#include "graphics_program_fragment.inc"


/* EN/RU: Contract/Договор — graphics_device_internal.h. */
FVM_Result fvm_graphics_program_run_raster(FVM_GraphicsDevice *device,
    const FvmRasterInput *inputs, unsigned int valid, FVM_GraphicsShaderOutputs2 *out, float *depth_out, float (*extra_out)[4])
{
    FVM_GraphicsHandle handle;
    const AgalPlan *plan;
    AgalInvocation views[FVM_FRAGMENT_SAMPLES];
    unsigned int i;
    FVM_Result result = fvm_graphics_program_get_bound(device, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    result = select_plan(device, handle, FVM_GRAPHICS_SHADER_FRAGMENT, &plan);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!inputs || !out || !(valid & FVM_FRAGMENT_CENTER) ||
        (valid & ~((1U << FVM_FRAGMENT_SAMPLES) - 1U)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < FVM_FRAGMENT_SAMPLES; ++i)
    {
        views[i].attributes = NULL;
        views[i].constants = (const float (*)[4])device->fragment_constants;
        views[i].varyings = inputs[i].varyings;
    }
    return fvm_agal_evaluate_samples(device, plan, views, FVM_GRAPHICS_AGAL2_FRAGMENT_CONSTANTS, valid, 1, out, depth_out, extra_out);
}


/* EN/RU: Contract/Договор — graphics_device_internal.h. */
FVM_Result fvm_graphics_program_run_quad(FVM_GraphicsDevice *device,
    const FvmRasterInput *inputs, unsigned int center, FVM_GraphicsShaderOutputs2 *out, float *depth_out, float (*extra_out)[4])
{
    FVM_GraphicsHandle handle;
    const AgalPlan *plan;
    AgalInvocation views[FVM_DERIVATIVE_SAMPLES];
    unsigned int i;
    FVM_Result result = fvm_graphics_program_get_bound(device, &handle);
    if (result == FVM_OK)
    {
        result = select_plan(device, handle, FVM_GRAPHICS_SHADER_FRAGMENT, &plan);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (!inputs || !out || center >= FVM_DERIVATIVE_SAMPLES || (!plan->derivatives && !plan->flow))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < FVM_DERIVATIVE_SAMPLES; ++i)
    {
        views[i].attributes = NULL;
        views[i].constants = (const float (*)[4])device->fragment_constants;
        views[i].varyings = inputs[i].varyings;
    }
    return fvm_agal_evaluate_quad(device, plan, views, center, out, depth_out, extra_out);
}


/* EN: Borrow the bound vertex plan. Old output callers must reject a high
 * varying before fetching geometry (provider reads).
 * RU: Заимствовать вершинный план. Старый выход должен отклонить высокий
 * varying до получения геометрии (чтения провайдера). */
static FVM_Result vertex_plan(FVM_GraphicsDevice *device, const AgalPlan **plan, int legacy)
{
    FVM_GraphicsHandle handle;
    FVM_Result result = fvm_graphics_program_get_bound(device, &handle);
    if (result == FVM_OK)
    {
        result = select_plan(device, handle, FVM_GRAPHICS_SHADER_VERTEX, plan);
    }
    if (result == FVM_OK && legacy && !legacy_admits(*plan))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return result;
}


/* EN: Fetch just the required attribute lanes from live geometry; evaluate
 * with the borrowed device bank and publish an independent full result.
 * RU: Получить требуемые атрибуты из живой геометрии; вычислить с
 * заимствованным банком устройства, опубликовать независимый полный выход. */
static FVM_Result run_vertex(FVM_GraphicsDevice *device, const AgalPlan *plan,
    size_t vertex, FVM_GraphicsShaderOutputs2 *out)
{
    FVM_GraphicsShaderInputs input;
    AgalInvocation view;
    FVM_Result result;
    memset(&input, 0, sizeof(input));
    input.struct_size = sizeof(input);
    result = fvm_graphics_vertex_read(device, vertex, plan->attributes, &input);
    if (result != FVM_OK)
    {
        return result;
    }
    view.attributes = (const float (*)[4])input.attributes;
    view.constants = (const float (*)[4])device->vertex_constants;
    view.varyings = NULL;
    return fvm_agal_evaluate_samples(device, plan, &view, FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS,
        FVM_FRAGMENT_CENTER, 1, out, NULL, NULL);
}


/* EN/RU: Contract/Договор — graphics_vertex.h. */
FVM_API FVM_Result fvm_graphics_program_run_bound_vertex(FVM_GraphicsDevice *device,
    size_t vertex, FVM_GraphicsShaderOutputs *out)
{
    const AgalPlan *plan;
    FVM_GraphicsShaderOutputs2 full;
    FVM_Result result;
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = vertex_plan(device, &plan, 1);
    if (result == FVM_OK)
    {
        result = run_vertex(device, plan, vertex, &full);
    }
    if (result == FVM_OK)
    {
        legacy_result(&full, out);
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_program2.h. */
FVM_API FVM_Result fvm_graphics_program_run_bound_vertex2(FVM_GraphicsDevice *device,
    size_t vertex, FVM_GraphicsShaderOutputs2 *out)
{
    const AgalPlan *plan;
    FVM_Result result;
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = vertex_plan(device, &plan, 0);
    return result == FVM_OK ? run_vertex(device, plan, vertex, out) : result;
}
