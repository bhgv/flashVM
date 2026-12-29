/* Copyright (c) 2026 bhgv
 * EN: Copy referenced AGAL sampler metadata from ready owner-local programs.
 * RU: Копирование метаданных семплеров из готовых локальных программ.
 */
#include "graphics_program_private.h"


/* EN: Borrow one referenced sampler from a ready program; owner thread.
 * RU: Заимствовать используемый семплер готовой программы; поток владельца. */
static FVM_Result read_sampler(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    unsigned int slot, const AgalSampler **out)
{
    const DeviceBuffer *entry = fvm_graphics_program_entry(device, handle);
    const GraphicsProgram *program;
    if (!entry || slot >= FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    program = (const GraphicsProgram *)entry->local;
    if (!program->ready)
    {
        return FVM_ERROR;
    }
    if (slot >= AGAL_PLAN_SAMPLERS(&program->fragment))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!program->fragment.samplers[slot].faces)
    {
        return FVM_NOT_FOUND;
    }
    *out = program->fragment.samplers + slot;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_sampler(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, unsigned int *out_faces,
    FVM_GraphicsSamplerState *out)
{
    if (slot >= FVM_GRAPHICS_TEXTURE_SLOTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_graphics_program_sampler2(device, handle, slot, out_faces, out);
}


/* EN/RU: Contract/Договор — graphics_program2.h. */
FVM_API FVM_Result fvm_graphics_program_sampler2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, unsigned int *out_faces,
    FVM_GraphicsSamplerState *out)
{
    const AgalSampler *sampler;
    FVM_GraphicsSamplerState state;
    FVM_Result result;
    if (!out_faces || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = read_sampler(device, handle, slot, &sampler);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_agal_sampler_state(sampler, &state);
    *out_faces = sampler->faces;
    *out = state;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_sampler_encoding(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, FVM_GraphicsTextureEncoding *out)
{
    if (slot >= FVM_GRAPHICS_TEXTURE_SLOTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_graphics_program_sampler_encoding2(device, handle, slot, out);
}


/* EN/RU: Contract/Договор — graphics_program2.h. */
FVM_API FVM_Result fvm_graphics_program_sampler_encoding2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, FVM_GraphicsTextureEncoding *out)
{
    const AgalSampler *sampler;
    FVM_Result result;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = read_sampler(device, handle, slot, &sampler);
    if (result == FVM_OK)
    {
        *out = (FVM_GraphicsTextureEncoding)sampler->encoding;
    }
    return result;
}


/* EN: Initial Stage3D state is repeat/nearest/no mip; lazy per slot.
 * RU: Начальное состояние Stage3D repeat/nearest/без mip, лениво по слоту. */
static void read_bank(FVM_GraphicsDevice *device, unsigned int slot, FVM_GraphicsSamplerState *out)
{
    if (device->sampler_states[slot].struct_size)
    {
        *out = device->sampler_states[slot];
    }
    else
    {
        fvm_graphics_sampler_init(out);
        out->address_u = FVM_GRAPHICS_TEXTURE_REPEAT;
        out->address_v = FVM_GRAPHICS_TEXTURE_REPEAT;
    }
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_set_sampler_state(FVM_GraphicsDevice *device,
    unsigned int slot, const FVM_GraphicsSamplerState *state)
{
    if (slot >= FVM_GRAPHICS_TEXTURE_SLOTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_graphics_program_set_sampler_state2(device, slot, state);
}


/* EN/RU: Contract/Договор — graphics_program2.h. */
FVM_API FVM_Result fvm_graphics_program_set_sampler_state2(FVM_GraphicsDevice *device,
    unsigned int slot, const FVM_GraphicsSamplerState *state)
{
    if (!device || slot >= FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS || !fvm_graphics_sampler_valid(state))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (slot >= FVM_GRAPHICS_TEXTURE_SLOTS && (device->constrained_profile || device->standard_constrained))
    {
        return FVM_UNSUPPORTED;
    }
    device->sampler_states[slot] = *state;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_get_sampler_state(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsSamplerState *out)
{
    if (slot >= FVM_GRAPHICS_TEXTURE_SLOTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_graphics_program_get_sampler_state2(device, slot, out);
}


/* EN/RU: Contract/Договор — graphics_program2.h. */
FVM_API FVM_Result fvm_graphics_program_get_sampler_state2(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsSamplerState *out)
{
    if (!device || slot >= FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (slot >= FVM_GRAPHICS_TEXTURE_SLOTS && (device->constrained_profile || device->standard_constrained))
    {
        return FVM_UNSUPPORTED;
    }
    read_bank(device, slot, out);
    return FVM_OK;
}


/* EN/RU: Contract/Договор — agal_private.h. */
void fvm_agal_apply_sampler_bank(FVM_GraphicsDevice *device, const AgalPlan *plan)
{
    unsigned int slot;
    for (slot = 0; slot < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++slot)
    {
        if (plan->samplers[slot].faces && !plan->samplers[slot].ignore)
        {
            fvm_agal_sampler_state(&plan->samplers[slot], &device->sampler_states[slot]);
        }
    }
}


/* EN/RU: Contract/Договор — agal_private.h. */
void fvm_agal_effective_sampler_state(FVM_GraphicsDevice *device, const AgalPlan *plan,
    unsigned int slot, int bound, FVM_GraphicsSamplerState *out)
{
    if (bound || plan->samplers[slot].ignore)
    {
        read_bank(device, slot, out);
    }
    else
    {
        fvm_agal_sampler_state(&plan->samplers[slot], out);
    }
}
