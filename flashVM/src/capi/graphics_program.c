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


/* EN: FP16 Standard Constrained permits eight varyings, eight samplers,
 * oc0 and no od. Check all writes, even those on just one branch, before
 * replacing the executable or applying its sampler state.
 * RU: Standard Constrained FP16 допускает восемь varying, восемь сэмплеров,
 * oc0 и запрещает od. Проверяем даже условные записи до замены программы
 * или её состояния сэмплеров. */
static FVM_Result standard_constrained_pair(const GraphicsProgram *pair)
{
    unsigned int i;
    if (pair->fragment.writes_depth || (pair->fragment.color_mask & ~1U))
    {
        return FVM_UNSUPPORTED;
    }
    for (i = FVM_GRAPHICS_AGAL_VARYINGS; i < FVM_GRAPHICS_AGAL2_VARYINGS; ++i)
    {
        if (pair->vertex.may_write[i] || pair->fragment.reads[i])
        {
            return FVM_UNSUPPORTED;
        }
    }
    for (i = FVM_GRAPHICS_TEXTURE_SLOTS; i < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++i)
    {
        if (pair->fragment.samplers[i].faces)
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_upload_options(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes, unsigned int flags)
{
    DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    GraphicsProgram *scratch;
    FVM_Result result;
    unsigned int i, vc, fc;
    size_t bytes;
    unsigned long retained;
    AgalInstruction *code;
    if (!entry || !vertex || !fragment || (flags & ~(FVM_GRAPHICS_PROGRAM_FP13_WRAP |
        FVM_GRAPHICS_PROGRAM_FP11_6_IGNORE | FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_agal_record_count(vertex, vertex_bytes, FVM_GRAPHICS_SHADER_VERTEX, flags, &vc);
    if (result == FVM_OK)
    {
        result = fvm_agal_record_count(fragment, fragment_bytes, FVM_GRAPHICS_SHADER_FRAGMENT, flags, &fc);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    /* EN: Bound both counts before size arithmetic, and charge only the
     * final retained pair. The previous pair remains live until commit.
     * RU: Ограничить числа до вычисления размера; учесть итоговую пару.
     * Прежняя пара жива до фиксации. */
    if ((size_t)vc + fc > ((size_t)-1 - sizeof(*scratch)) / sizeof(*code))
    {
        return FVM_OUT_OF_MEMORY;
    }
    bytes = sizeof(*scratch) + ((size_t)vc + fc) * sizeof(*code);
    retained = device->info.used_bytes - (unsigned long)entry->bytes;
    if (bytes > device->config.byte_limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    scratch = (GraphicsProgram *)malloc(bytes);
    if (!scratch)
    {
        return FVM_OUT_OF_MEMORY;
    }
    code = (AgalInstruction *)(scratch + 1);
    result = fvm_agal_decode(vertex, vertex_bytes, FVM_GRAPHICS_SHADER_VERTEX, flags,
        code, vc, &scratch->vertex);
    if (result == FVM_OK)
    {
        result = fvm_agal_decode(fragment, fragment_bytes, FVM_GRAPHICS_SHADER_FRAGMENT, flags,
            code + vc, fc, &scratch->fragment);
    }
    if (result == FVM_OK && device->standard_constrained)
    {
        result = standard_constrained_pair(scratch);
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
        for (i = 0; i < FVM_GRAPHICS_AGAL2_VARYINGS; ++i)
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
        entry->bytes = bytes;
        device->info.used_bytes = retained + (unsigned long)bytes;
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


/* EN/RU: Contract/Договор — graphics_device_internal.h. */
FVM_Result fvm_graphics_program_preflight_textures(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const unsigned long *forbidden_textures, unsigned int forbidden_count,
    unsigned int *reads_per_fragment, unsigned int *helper_steps, unsigned int *quad)
{
    const DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    const GraphicsProgram *program;
    FVM_GraphicsSamplerState states[FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS];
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
    if (forbidden_count)
    {
        for (i = 0; i < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++i)
        {
            unsigned int j;
            for (j = 0; j < forbidden_count; ++j)
            {
                if (forbidden_textures[j] && program->fragment.samplers[i].faces &&
                    device->texture_bindings[i] == forbidden_textures[j])
                {
                    return FVM_INVALID_ARGUMENT;
                }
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
    if (program->fragment.derivatives || (program->fragment.flow && helpers))
    {
        helpers = FVM_DERIVATIVE_SAMPLES - 1U;
    }
    *reads_per_fragment = reads * (1U + helpers);
    *helper_steps = helpers * program->fragment.count;
    if (quad)
    {
        *quad = helpers == FVM_DERIVATIVE_SAMPLES - 1U;
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device_internal.h. */
FVM_Result fvm_graphics_program_draw_steps(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    unsigned int *vertex_steps, unsigned int *fragment_steps, unsigned int *depth,
    unsigned int color_mask)
{
    const DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    const GraphicsProgram *program;
    int extended;
    if (!entry || !vertex_steps || !fragment_steps || !depth || vertex_steps == fragment_steps ||
        depth == vertex_steps || depth == fragment_steps)
    {
        return FVM_INVALID_ARGUMENT;
    }
    program = (const GraphicsProgram *)entry->local;
    if (!program->ready)
    {
        return FVM_ERROR;
    }
    if (program->fragment.color_mask != color_mask)
    {
        return FVM_UNSUPPORTED;
    }
    extended = program->vertex.version == AGAL2_VERSION || program->fragment.version == AGAL2_VERSION;
    *vertex_steps = extended ? program->vertex.count : 0U;
    *fragment_steps = extended ? program->fragment.count : 0U;
    *depth = program->fragment.writes_depth;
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
    limit = stage == FVM_GRAPHICS_SHADER_VERTEX ?
        (flags ? FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS : FVM_GRAPHICS_AGAL_CONSTANTS) :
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
