/* Copyright (c) 2026 bhgv
 * EN: Weak device texture slots independent of the graphics provider ABI.
 * RU: Слабые текстурные слоты устройства независимо от ABI провайдера.
 */
#include "graphics_device_internal.h"


/* EN/RU: Contract/Договор — graphics_sampler.h. */
FVM_API FVM_Result fvm_graphics_texture_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture)
{
    const DeviceBuffer *entry;
    if (!device || slot >= FVM_GRAPHICS_TEXTURE_SLOTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (!texture.owner && !texture.token)
    {
        device->texture_bindings[slot] = 0;
        return FVM_OK;
    }
    entry = fvm_graphics_device_lookup(device, texture);
    if (!entry || !entry->native || !entry->texture.faces)
    {
        return FVM_INVALID_ARGUMENT;
    }
    device->texture_bindings[slot] = texture.token;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_sampler.h. */
FVM_API FVM_Result fvm_graphics_texture_get_bound(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle *out)
{
    FVM_GraphicsHandle handle;
    if (!device || !out || slot >= FVM_GRAPHICS_TEXTURE_SLOTS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (!device->texture_bindings[slot])
    {
        return FVM_NOT_FOUND;
    }
    handle.owner = device;
    handle.token = device->texture_bindings[slot];
    *out = handle;
    return FVM_OK;
}
