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
    if (!entry || slot >= FVM_GRAPHICS_TEXTURE_SLOTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    program = (const GraphicsProgram *)entry->local;
    if (!program->ready)
    {
        return FVM_ERROR;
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
    fvm_graphics_sampler_init(&state);
    state.address_u = (FVM_GraphicsTextureAddress)sampler->address;
    state.address_v = state.address_u;
    state.mip = (FVM_GraphicsMipFilter)sampler->mip;
    state.filter = (FVM_GraphicsTextureFilter)sampler->filter;
    *out_faces = sampler->faces;
    *out = state;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_program.h. */
FVM_API FVM_Result fvm_graphics_program_sampler_encoding(FVM_GraphicsDevice *device,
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
