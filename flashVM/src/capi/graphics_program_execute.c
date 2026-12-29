/* Copyright (c) 2026 bhgv
 * EN: Native program execution, explicit and context-owned constant-bank views.
 * RU: Исполнение нативных программ с явными банками и банками контекста.
 */
#include "graphics_program_private.h"
#include <string.h>


/* EN: Check both borrowed records and token, then evaluate the selected plan
 * with the provided bank (null means the legacy array). No retention.
 * RU: Проверить записи и токен, затем выполнить выбранный план с данным
 * банком (null — старый массив). Ничего не удерживать. */
static FVM_Result run(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, const float (*bank)[4], unsigned int bank_count,
    FVM_GraphicsShaderOutputs *out)
{
    DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    const GraphicsProgram *program;
    if (!entry || !inputs || !out || inputs->struct_size != sizeof(*inputs) ||
        out->struct_size != sizeof(*out) ||
        (stage != FVM_GRAPHICS_SHADER_VERTEX && stage != FVM_GRAPHICS_SHADER_FRAGMENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    program = (const GraphicsProgram *)entry->local;
    if (!program->ready)
    {
        return FVM_ERROR;
    }
    return fvm_agal_evaluate(device, stage == FVM_GRAPHICS_SHADER_VERTEX ?
        &program->vertex : &program->fragment, inputs, bank, bank_count, device->bound_program == handle.token, out);
}



/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_run(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out)
{
    return run(device, handle, stage, inputs, NULL, FVM_GRAPHICS_AGAL_CONSTANTS, out);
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
    return run(device, handle, stage, inputs, bank->rows, FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS, out);
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_run_bound(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs,
    FVM_GraphicsShaderOutputs *out)
{
    FVM_GraphicsHandle handle;
    FVM_GraphicsShaderInputs snapshot;
    FVM_GraphicsShaderConstantBank bank;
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
    /* EN: Copy only caller lanes that are part of this interface.
     * RU: Копировать только компоненты, входящие в этот интерфейс. */
    memset(&snapshot, 0, sizeof(snapshot));
    memset(&bank, 0, sizeof(bank));
    bank.struct_size = sizeof(bank);
    snapshot.struct_size = sizeof(snapshot);
    if (stage == FVM_GRAPHICS_SHADER_VERTEX)
    {
        memcpy(snapshot.attributes, inputs->attributes, sizeof(snapshot.attributes));
        memcpy(bank.rows, device->vertex_constants, sizeof(device->vertex_constants));
    }
    else
    {
        memcpy(snapshot.varyings, inputs->varyings, sizeof(snapshot.varyings));
        memcpy(bank.rows, device->fragment_constants, sizeof(device->fragment_constants));
    }
    return fvm_graphics_program_run_extended(device, handle, stage, &snapshot, &bank, out);
}


/* EN/RU: Contract/Договор — graphics_device_internal.h. */
FVM_Result fvm_graphics_program_run_raster(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderInputs *inputs, unsigned int valid, FVM_GraphicsShaderOutputs *out)
{
    FVM_GraphicsHandle handle;
    const DeviceBuffer *entry;
    const GraphicsProgram *program;
    unsigned int i;
    FVM_Result result = fvm_graphics_program_get_bound(device, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    entry = fvm_graphics_program_entry(device, handle);
    if (!entry || !((const GraphicsProgram *)entry->local)->ready)
    {
        return FVM_ERROR;
    }
    program = (const GraphicsProgram *)entry->local;
    for (i = 0; i < FVM_FRAGMENT_SAMPLES; ++i)
    {
        if (valid & (1U << i))
        {
            memcpy(inputs[i].constants, device->fragment_constants, sizeof(device->fragment_constants));
        }
    }
    return fvm_agal_evaluate_raster(device, &program->fragment, inputs, valid, 1, out);
}


/* EN/RU: Contract/Договор — graphics_vertex.h. */
FVM_API FVM_Result fvm_graphics_program_run_bound_vertex(FVM_GraphicsDevice *device,
    size_t vertex, FVM_GraphicsShaderOutputs *out)
{
    FVM_GraphicsHandle handle;
    const DeviceBuffer *entry;
    const GraphicsProgram *program;
    FVM_GraphicsShaderInputs input;
    FVM_Result result;
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_program_get_bound(device, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    entry = fvm_graphics_program_entry(device, handle);
    if (!entry || !((const GraphicsProgram *)entry->local)->ready)
    {
        return FVM_ERROR;
    }
    program = (const GraphicsProgram *)entry->local;
    memset(&input, 0, sizeof(input));
    input.struct_size = sizeof(input);
    result = fvm_graphics_vertex_read(device, vertex, program->vertex.attributes, &input);
    if (result != FVM_OK)
    {
        return result;
    }
    return fvm_agal_evaluate(device, &program->vertex, &input,
        (const float (*)[4])device->vertex_constants, FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS, 1, out);
}
