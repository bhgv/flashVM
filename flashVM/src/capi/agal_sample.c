/* Copyright (c) 2026 bhgv
 * EN: AGAL fs validation and dispatch to the shared RGBA8 sampler.
 * RU: Проверка AGAL fs и вызов общего сэмплера RGBA8.
 */
#include "agal_private.h"
#include "graphics_streaming.h"
#include <float.h>
#include <math.h>


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_sampler_preflight(FVM_GraphicsDevice *device, const AgalPlan *plan,
    int bound, FVM_GraphicsSamplerState *states)
{
    FVM_GraphicsHandle handle;
    FVM_GraphicsTextureInfo info;
    FVM_GraphicsTextureEncoding encoding;
    unsigned int slot;
    const DeviceBuffer *entry;
    FVM_Result result;
    for (slot = 0; slot < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++slot)
    {
        if (plan->samplers[slot].faces)
        {
            result = fvm_graphics_texture_get_bound2(device, slot, &handle);
            if (result != FVM_OK)
            {
                return result;
            }
            info.struct_size = sizeof(info);
            result = fvm_graphics_texture_info(device, handle, &info);
            if (result != FVM_OK)
            {
                return result;
            }
            result = fvm_graphics_texture_encoding(device, handle, &encoding);
            if (result != FVM_OK)
            {
                return result;
            }
            if (encoding != (FVM_GraphicsTextureEncoding)plan->samplers[slot].encoding &&
                !(encoding == FVM_GRAPHICS_TEXTURE_RGBA16F && plan->version == AGAL2_VERSION &&
                  plan->samplers[slot].encoding == FVM_GRAPHICS_TEXTURE_RGBA))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (info.faces != plan->samplers[slot].faces)
            {
                return FVM_INVALID_ARGUMENT;
            }
            /* EN: Reject incompatible rectangle sampling before any shader work.
             * RU: Отклонить несовместимый семплер до выполнения шейдера. */
            fvm_agal_effective_sampler_state(device, plan, slot, bound, states + slot);
            /* EN: A bound/ignored sampler can change after upload. Never
             * allow mip in a branch or after a lexical KIL in a flow plan.
             * RU: Привязанное/ignored состояние может измениться после upload.
             * Не допускать mip внутри ветви или после KIL в плане с ветвлением. */
            if (plan->flow && (plan->unsafe_flow_mips & (1U << slot)) &&
                states[slot].mip != FVM_GRAPHICS_MIP_NONE)
            {
                return FVM_UNSUPPORTED;
            }
            entry = fvm_graphics_device_lookup(device, handle);
            if (!entry || ((entry->rectangle || info.faces == FVM_GRAPHICS_TEXTURE_CUBE) &&
                (states[slot].address_u != FVM_GRAPHICS_TEXTURE_CLAMP ||
                 states[slot].address_v != FVM_GRAPHICS_TEXTURE_CLAMP)) ||
                (entry->rectangle && states[slot].mip != FVM_GRAPHICS_MIP_NONE) ||
                !fvm_graphics_streaming_ready(entry))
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
void fvm_agal_sampler_state(const AgalSampler *sampler, FVM_GraphicsSamplerState *out)
{
    fvm_graphics_sampler_init(out);
    /* EN: Wire 2 repeats V only, wire 3 repeats U only.
     * RU: Код 2 повторяет только V, код 3 только U. */
    out->address_u = sampler->address == 1U || sampler->address == 3U ?
        FVM_GRAPHICS_TEXTURE_REPEAT : FVM_GRAPHICS_TEXTURE_CLAMP;
    out->address_v = sampler->address == 1U || sampler->address == 2U ?
        FVM_GRAPHICS_TEXTURE_REPEAT : FVM_GRAPHICS_TEXTURE_CLAMP;
    out->filter = (FVM_GraphicsTextureFilter)sampler->filter;
    out->mip = (FVM_GraphicsMipFilter)sampler->mip;
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_sample(FVM_GraphicsDevice *device, const AgalSampler *sampler,
    const FVM_GraphicsSamplerState *state, unsigned int slot, short bias, double lod, const double *coordinates, float *out)
{
    FVM_GraphicsHandle handle;
    FVM_Result result = fvm_graphics_texture_get_bound2(device, slot, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    lod += bias / AGAL_BIAS_SCALE;
    if (sampler->faces == FVM_GRAPHICS_TEXTURE_CUBE)
    {
        return fvm_graphics_texture_sample_cube(device, handle, coordinates[0],
            coordinates[1], coordinates[2], lod, state, out);
    }
    return fvm_graphics_texture_sample_face(device, handle, 0, coordinates[0],
        coordinates[1], lod, state, out);
}


/* EN: Project onto the center direction's dominant cube face. Orientation
 * signs and swapping axes do not change the length of the projected delta.
 * Return false if the neighbor crosses the projection plane.
 * RU: Проецировать на доминирующую грань центрального направления.
 * Знаки и порядок осей не меняют длину разности. Отказ при пересечении плоскости. */
static int cube_uv(const double *direction, unsigned int major, double sign, double *uv)
{
    double denominator = direction[major] * sign;
    if (!(denominator > 0.0))
    {
        return 0;
    }
    uv[0] = 0.5 * direction[(major + 1U) % 3U] / denominator;
    uv[1] = 0.5 * direction[(major + 2U) % 3U] / denominator;
    return 1;
}


/* EN/RU: Contract/Договор — agal_private.h. */
FVM_Result fvm_agal_lod(FVM_GraphicsDevice *device, const AgalSampler *sampler,
    const FVM_GraphicsSamplerState *state, unsigned int slot, double coordinates[FVM_FRAGMENT_SAMPLES][4],
    unsigned int valid, double *out)
{
    FVM_GraphicsHandle handle;
    FVM_GraphicsTextureInfo info;
    double center[2];
    double rho_squared = 0.0;
    double sign = 1.0;
    unsigned int major = 0;
    unsigned int i;
    FVM_Result result;

    *out = 0.0;
    if (state->mip == FVM_GRAPHICS_MIP_NONE || valid == FVM_FRAGMENT_CENTER)
    {
        return FVM_OK;
    }
    result = fvm_graphics_texture_get_bound2(device, slot, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    info.struct_size = sizeof(info);
    result = fvm_graphics_texture_info(device, handle, &info);
    if (result != FVM_OK)
    {
        return result;
    }
    if (sampler->faces == FVM_GRAPHICS_TEXTURE_CUBE)
    {
        for (i = 1; i < 3U; ++i)
        {
            if (fabs(coordinates[0][i]) > fabs(coordinates[0][major]))
            {
                major = i;
            }
        }
        sign = coordinates[0][major] < 0.0 ? -1.0 : 1.0;
        if (!cube_uv(coordinates[0], major, sign, center))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else
    {
        center[0] = coordinates[0][0];
        center[1] = coordinates[0][1];
    }
    for (i = 1; i < FVM_FRAGMENT_SAMPLES; ++i)
    {
        double uv[2];
        double du;
        double dv;
        double distance;
        if (!(valid & (1U << i)))
        {
            continue;
        }
        if (sampler->faces == FVM_GRAPHICS_TEXTURE_CUBE)
        {
            if (!cube_uv(coordinates[i], major, sign, uv))
            {
                /* A singular projection has no finite footprint. Select the
                 * coarsest level with room for any signed AGAL bias.
                 * Сингулярная проекция: грубейший mip с запасом на bias. */
                *out = 0.5 * log(DBL_MAX) / log(2.0);
                return FVM_OK;
            }
        }
        else
        {
            uv[0] = coordinates[i][0];
            uv[1] = coordinates[i][1];
        }
        du = (uv[0] - center[0]) * info.width;
        dv = (uv[1] - center[1]) * info.height;
        distance = du * du + dv * dv;
        if (distance > rho_squared)
        {
            rho_squared = distance;
        }
    }
    /* Zero footprint remains magnification even with a finite positive bias.
     * Нулевой footprint остаётся увеличением при любом конечном bias. */
    *out = rho_squared > 0.0 ? 0.5 * log(rho_squared) / log(2.0) : -DBL_MAX;
    return FVM_OK;
}
