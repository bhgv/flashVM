/* Copyright (c) 2026 bhgv
 * EN: Public complete fragment results using the existing evaluation path.
 * RU: Публичные полные выходы фрагмента через общий путь исполнения.
 */


/* EN: Borrow explicit inputs or bound constants and publish the complete
 * fragment record on success. Never adapt partial output on failure.
 * RU: Заимствовать входы или константы устройства и публиковать полный
 * результат при успехе. При ошибке не выдавать частичный результат. */
static FVM_Result run_fragment_result(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    const FVM_GraphicsShaderInputs2 *inputs, int bound_bank, FVM_GraphicsShaderFragmentOutputs2 *out)
{
    const AgalPlan *plan;
    AgalInvocation view;
    FVM_GraphicsShaderOutputs2 primary;
    FVM_GraphicsShaderFragmentOutputs2 result;
    unsigned int count = FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS;
    FVM_Result status;
    if (!inputs || inputs->struct_size != sizeof(*inputs) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = select_plan(device, handle, FVM_GRAPHICS_SHADER_FRAGMENT, &plan);
    if (status != FVM_OK)
    {
        return status;
    }
    memset(&result, 0, sizeof(result));
    result.struct_size = sizeof(result);
    view.attributes = inputs->attributes;
    view.varyings = inputs->varyings;
    view.constants = bound_bank ? bound_constants(device, FVM_GRAPHICS_SHADER_FRAGMENT, &count) : inputs->constants;
    status = fvm_agal_evaluate_samples(device, plan, &view, count, FVM_FRAGMENT_CENTER,
        device->bound_program == handle.token, &primary, &result.depth, result.colors + 1U);
    if (status == FVM_OK)
    {
        result.discarded = primary.discarded;
        if (!result.discarded)
        {
            result.colors_written = plan->color_mask;
            result.depth_written = plan->writes_depth;
            memcpy(result.colors[0], primary.output, sizeof(primary.output));
        }
        *out = result;
    }
    return status;
}


/* EN/RU: Contract/Договор — graphics_program2.h. */
FVM_API FVM_Result fvm_graphics_program_run_fragment2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const FVM_GraphicsShaderInputs2 *inputs, FVM_GraphicsShaderFragmentOutputs2 *out)
{
    return run_fragment_result(device, handle, inputs, 0, out);
}


/* EN/RU: Contract/Договор — graphics_program2.h. */
FVM_API FVM_Result fvm_graphics_program_run_bound_fragment2(FVM_GraphicsDevice *device,
    const FVM_GraphicsShaderInputs2 *inputs, FVM_GraphicsShaderFragmentOutputs2 *out)
{
    FVM_GraphicsHandle handle;
    FVM_Result status;
    if (!inputs || inputs->struct_size != sizeof(*inputs) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = fvm_graphics_program_get_bound(device, &handle);
    return status == FVM_OK ? run_fragment_result(device, handle, inputs, 1, out) : status;
}
