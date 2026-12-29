/* Copyright (c) 2026 bhgv
 * EN: Transactional native AGAL program pairs in the common device registry.
 * RU: Транзакционные пары AGAL в общей таблице ресурсов устройства.
 */
#include "graphics_device_internal.h"
#include "graphics_program_private.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>


/* EN: Release the owner's complete program payload, no provider work.
 * RU: Освободить весь ресурс программы владельца, без работы провайдера. */
static void release_program(void *payload)
{
    free(payload);
}


/* EN: Borrow only an active program entry of the same device.
 * RU: Заимствовать только живую запись программы своего устройства. */
DeviceBuffer *fvm_graphics_program_entry(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    return entry && entry->local_dispose == release_program && entry->local ? entry : NULL;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_create(FVM_GraphicsDevice *device, FVM_GraphicsHandle *out)
{
    DeviceBuffer *entry;
    GraphicsProgram *program;
    FVM_Result result;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_device_prepare_storage(device, sizeof(GraphicsProgram), &entry);
    if (result != FVM_OK)
    {
        return result;
    }
    program = (GraphicsProgram *)calloc(1, sizeof(*program));
    if (!program)
    {
        return FVM_OUT_OF_MEMORY;
    }
    entry->local = program;
    entry->local_dispose = release_program;
    fvm_graphics_device_publish_storage(device, entry, sizeof(*program), out);
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_upload(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes)
{
    return fvm_graphics_program_upload_options(device, handle, vertex, vertex_bytes, fragment, fragment_bytes, 0);
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_upload_options(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes, unsigned int flags)
{
    DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    GraphicsProgram *scratch;
    FVM_Result result;
    unsigned int i;
    if (!entry || !vertex || !fragment || (flags & ~(FVM_GRAPHICS_PROGRAM_FP13_WRAP |
        FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE | FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    scratch = (GraphicsProgram *)malloc(sizeof(*scratch));
    if (!scratch)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_agal_decode(vertex, vertex_bytes, FVM_GRAPHICS_SHADER_VERTEX, flags, &scratch->vertex);
    if (result == FVM_OK)
    {
        result = fvm_agal_decode(fragment, fragment_bytes, FVM_GRAPHICS_SHADER_FRAGMENT, flags,
            &scratch->fragment);
    }
    if (result == FVM_OK && device->constrained_profile)
    {
        result = fvm_agal_constrained_plan(&scratch->vertex);
        if (result == FVM_OK)
        {
            result = fvm_agal_constrained_plan(&scratch->fragment);
        }
    }
    if (result == FVM_OK)
    {
        for (i = 0; i < FVM_GRAPHICS_AGAL_VARYINGS; ++i)
        {
            if ((scratch->vertex.writes[i] & scratch->fragment.reads[i]) != scratch->fragment.reads[i])
            {
                result = FVM_INVALID_ARGUMENT;
                break;
            }
        }
    }
    if (result == FVM_OK)
    {
        scratch->ready = 1;
        release_program(entry->local);
        entry->local = scratch;
        if (device->bound_program == handle.token)
        {
            fvm_agal_apply_sampler_bank(device, &scratch->fragment);
        }
    }
    else
    {
        free(scratch);
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_run(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    const FVM_GraphicsShaderInputs *inputs, FVM_GraphicsShaderOutputs *out)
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
        &program->vertex : &program->fragment, inputs, device->bound_program == handle.token, out);
}


/* EN/RU: Contract/Договор — graphics_device_internal.h. */
FVM_Result fvm_graphics_program_preflight_textures(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned long forbidden_texture, unsigned int *reads_per_fragment, unsigned int *helper_steps)
{
    const DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    const GraphicsProgram *program;
    FVM_GraphicsSamplerState states[FVM_GRAPHICS_TEXTURE_SLOTS];
    FVM_Result result;
    unsigned int reads = 0;
    unsigned int helpers = 0;
    unsigned int i;
    if (!entry || !reads_per_fragment || !helper_steps)
    {
        return FVM_INVALID_ARGUMENT;
    }
    program = (const GraphicsProgram *)entry->local;
    if (!program->ready)
    {
        return FVM_ERROR;
    }
    result = fvm_agal_sampler_preflight(device, &program->fragment, device->bound_program == handle.token, states);
    if (result != FVM_OK)
    {
        return result;
    }
    /* EN: Reject feedback from any referenced slot of the target object,
     * even if its other mip or face could be read by a shader.
     * RU: Запретить обратную связь через используемый слот целевой текстуры,
     * даже если шейдер мог читать другие mip или грань. */
    if (forbidden_texture)
    {
        for (i = 0; i < FVM_GRAPHICS_TEXTURE_SLOTS; ++i)
        {
            if (program->fragment.samplers[i].faces && device->texture_bindings[i] == forbidden_texture)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    for (i = 0; i < program->fragment.count; ++i)
    {
        const AgalInstruction *ins = program->fragment.code + i;
        if (ins->opcode == AGAL_TEX)
        {
            const FVM_GraphicsSamplerState *sampler = states + ins->b.reg;
            unsigned int cost = sampler->filter == FVM_GRAPHICS_TEXTURE_LINEAR ? 4U : 1U;
            if (sampler->mip == FVM_GRAPHICS_MIP_LINEAR)
            {
                cost *= 2U;
            }
            reads += cost;
            if (sampler->mip != FVM_GRAPHICS_MIP_NONE)
            {
                helpers = FVM_FRAGMENT_SAMPLES - 1U;
            }
        }
    }
    /* EN: A mipmapped sample can depend on earlier texture results. Charge
     * all helper reads and instructions, including earlier non-mip samples.
     * RU: Mip-выборка может зависеть от прошлых tex; учесть все чтения и
     * команды соседей, включая ранние выборки без mip. */
    *reads_per_fragment = reads * (1U + helpers);
    *helper_steps = helpers * program->fragment.count;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    if (!entry)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_graphics_device_release_storage(device, entry);
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_glsl(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage, FVM_GraphicsShaderDialect dialect,
    char *text, size_t capacity, size_t *required)
{
    DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    const GraphicsProgram *program;
    const AgalPlan *plan;
    size_t bytes;
    if (!entry || !required || (!text && capacity) ||
        (stage != FVM_GRAPHICS_SHADER_VERTEX && stage != FVM_GRAPHICS_SHADER_FRAGMENT) ||
        (dialect != FVM_GRAPHICS_GLSL_120 && dialect != FVM_GRAPHICS_ESSL_100))
    {
        return FVM_INVALID_ARGUMENT;
    }
    program = (const GraphicsProgram *)entry->local;
    if (!program->ready)
    {
        return FVM_ERROR;
    }
    plan = stage == FVM_GRAPHICS_SHADER_VERTEX ? &program->vertex : &program->fragment;
    bytes = fvm_agal_glsl(plan, dialect, NULL);
    if (text && capacity < bytes)
    {
        *required = bytes;
        return FVM_OUT_OF_MEMORY;
    }
    if (text)
    {
        fvm_agal_glsl(plan, dialect, text);
    }
    *required = bytes;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_bind(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry;
    if (!device)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (!handle.owner && !handle.token)
    {
        device->bound_program = 0;
        return FVM_OK;
    }
    entry = fvm_graphics_program_entry(device, handle);
    if (!entry || !((const GraphicsProgram *)entry->local)->ready)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_agal_apply_sampler_bank(device, &((const GraphicsProgram *)entry->local)->fragment);
    device->bound_program = handle.token;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_get_bound(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle *out)
{
    FVM_GraphicsHandle handle;
    if (!device || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (!device->bound_program)
    {
        return FVM_NOT_FOUND;
    }
    handle.owner = device;
    handle.token = device->bound_program;
    *out = handle;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_set_constants(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, unsigned int first, unsigned int count,
    const float *values, size_t value_count)
{
    return fvm_graphics_program_set_constants_options(device, stage, first, count, values, value_count, 0);
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_set_constants_options(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, unsigned int first, unsigned int count,
    const float *values, size_t value_count, unsigned int flags)
{
    unsigned int limit;
    size_t i;
    if (!device || (flags & ~FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET) ||
        (stage != FVM_GRAPHICS_SHADER_VERTEX && stage != FVM_GRAPHICS_SHADER_FRAGMENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (flags && device->constrained_profile)
    {
        return FVM_UNSUPPORTED;
    }
    limit = stage == FVM_GRAPHICS_SHADER_VERTEX ? FVM_GRAPHICS_AGAL_CONSTANTS :
        (flags ? FVM_GRAPHICS_AGAL2_FRAGMENT_CONSTANTS : FVM_GRAPHICS_AGAL_FRAGMENT_CONSTANTS);
    if (first > limit || count > limit - first ||
        value_count != (size_t)count * 4U || (count && !values))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < value_count; ++i)
    {
        if (!(values[i] >= -FLT_MAX && values[i] <= FLT_MAX))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (count)
    {
        float (*bank)[4] = stage == FVM_GRAPHICS_SHADER_VERTEX ?
            device->vertex_constants : device->fragment_constants;
        memcpy(bank + first, values, value_count * sizeof(float));
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_run_bound(FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, const FVM_GraphicsShaderInputs *inputs,
    FVM_GraphicsShaderOutputs *out)
{
    FVM_GraphicsHandle handle;
    FVM_GraphicsShaderInputs snapshot;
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
    snapshot.struct_size = sizeof(snapshot);
    if (stage == FVM_GRAPHICS_SHADER_VERTEX)
    {
        memcpy(snapshot.attributes, inputs->attributes, sizeof(snapshot.attributes));
        memcpy(snapshot.constants, device->vertex_constants, sizeof(device->vertex_constants));
    }
    else
    {
        memcpy(snapshot.varyings, inputs->varyings, sizeof(snapshot.varyings));
        memcpy(snapshot.constants, device->fragment_constants, sizeof(device->fragment_constants));
    }
    return fvm_graphics_program_run(device, handle, stage, &snapshot, out);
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
    memcpy(input.constants, device->vertex_constants, sizeof(device->vertex_constants));
    return fvm_agal_evaluate(device, &program->vertex, &input, 1, out);
}
