/* Copyright (c) 2026 bhgv
 * EN: AGAL fs validation and dispatch to the shared RGBA8 sampler.
 * RU: Проверка AGAL fs и вызов общего сэмплера RGBA8.
 */
#include "agal_private.h"
#include "graphics_device_internal.h"


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_sampler_preflight(FVM_GraphicsDevice *device, const AgalPlan *plan)
{
    FVM_GraphicsHandle handle;
    FVM_GraphicsTextureInfo info;
    unsigned int slot;
    FVM_Result result;
    for (slot = 0; slot < FVM_GRAPHICS_TEXTURE_SLOTS; ++slot)
    {
        if (plan->samplers[slot].faces)
        {
            result = fvm_graphics_texture_get_bound(device, slot, &handle);
            if (result != FVM_OK)
            {
                return result;
            }
            /* EN: Reject destination feedback before any shader/provider reads.
             * RU: Отклонить обратную связь с целью до чтения шейдера/провайдера. */
            if (device->target.texture.token == handle.token)
            {
                return FVM_INVALID_ARGUMENT;
            }
            info.struct_size = sizeof(info);
            result = fvm_graphics_texture_info(device, handle, &info);
            if (result != FVM_OK)
            {
                return result;
            }
            if (info.faces != plan->samplers[slot].faces)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (!device->geometry.buffer_read)
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_sample(FVM_GraphicsDevice *device, const AgalSampler *sampler,
    unsigned int slot, short bias, const double *coordinates, float *out)
{
    FVM_GraphicsHandle handle;
    FVM_GraphicsSamplerState state;
    FVM_Result result = fvm_graphics_texture_get_bound(device, slot, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    if (device->target.texture.token == handle.token)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_graphics_sampler_init(&state);
    state.address_u = (FVM_GraphicsTextureAddress)sampler->address;
    state.address_v = state.address_u;
    state.filter = (FVM_GraphicsTextureFilter)sampler->filter;
    state.mip = (FVM_GraphicsMipFilter)sampler->mip;
    /* EN: CPU reference invocation has no implicit derivatives yet. Bias
     * is applied to base LOD zero, rather than inventing screen gradients.
     * RU: У CPU-вызова пока нет производных. Bias применяется к LOD ноль,
     * без вымышленных экранных градиентов. */
    if (sampler->faces == FVM_GRAPHICS_TEXTURE_CUBE)
    {
        return fvm_graphics_texture_sample_cube(device, handle, coordinates[0],
            coordinates[1], coordinates[2], bias / AGAL_BIAS_SCALE, &state, out);
    }
    return fvm_graphics_texture_sample_face(device, handle, 0, coordinates[0],
        coordinates[1], bias / AGAL_BIAS_SCALE, &state, out);
}
