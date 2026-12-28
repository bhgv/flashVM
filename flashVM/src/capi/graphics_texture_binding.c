/* Copyright (c) 2026 bhgv
 * EN: Common device-owned AGAL1 texture slots with weak native tokens.
 * RU: Общие слоты текстур AGAL1 со слабыми нативными токенами устройства.
 */
#include "graphics_device_internal.h"


/* EN/RU: Public contract / Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture)
{
    const DeviceBuffer *entry;
    if (!device || slot >= FVM_GRAPHICS_AGAL_SAMPLERS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (texture.owner || texture.token)
    {
        entry = fvm_graphics_device_lookup(device, texture);
        if (!entry || !entry->native || !entry->texture.faces)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    device->texture_bindings[slot] = texture;
    return FVM_OK;
}


/* EN/RU: Public contract / Договор — graphics_texture.h. */
FVM_API FVM_Result fvm_graphics_texture_get_binding(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle *out)
{
    if (!device || !out || slot >= FVM_GRAPHICS_AGAL_SAMPLERS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (!device->texture_bindings[slot].token)
    {
        return FVM_NOT_FOUND;
    }
    *out = device->texture_bindings[slot];
    return FVM_OK;
}
