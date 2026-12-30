/* Copyright (c) 2026 bhgv
 * EN: Common bounded device and resource lifetime, independent of provider.
 * RU: Общие пределы устройства и жизнь ресурсов независимо от провайдера.
 */
#include "graphics_device_internal.h"
#include "graphics_acceleration.h"
#include "graphics_stencil_private.h"
#include "graphics_target_private.h"
#include "graphics_multisample_private.h"
#include <stdlib.h>
#include <string.h>


/* EN: Validate all required callbacks before ownership transfer.
 * RU: Проверить все обязательные callback до передачи владения. */
static int valid_backend(const FVM_GraphicsBackend *backend)
{
    return backend && backend->struct_size == sizeof(*backend) &&
        backend->abi == FVM_GRAPHICS_DEVICE_ABI && backend->configure &&
        backend->clear && backend->present && backend->readback &&
        backend->buffer_create && backend->buffer_upload && backend->buffer_dispose &&
        backend->finish && backend->drop && backend->lose && backend->restore && backend->dispose;
}


/* EN: Check exact public config and portable bounds.
 * RU: Проверить точный config и переносимые пределы. */
static int valid_config(const FVM_GraphicsDeviceConfig *config)
{
    return config && config->struct_size == sizeof(*config) &&
        config->byte_limit && config->byte_limit <= FVM_GRAPHICS_DEVICE_MAX_BYTES &&
        config->buffer_limit && config->buffer_limit <= FVM_GRAPHICS_DEVICE_MAX_RESOURCES;
}


/* EN: Resolve a live same-device token; do not dereference a foreign owner.
 * RU: Разрешить живой свой токен, не разыменовывать чужого владельца. */
DeviceBuffer *fvm_graphics_device_lookup(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    unsigned int i;
    if (!device || handle.owner != device || !handle.token || device->info.lost)
    {
        return NULL;
    }
    for (i = 0; i < device->config.buffer_limit; ++i)
    {
        DeviceBuffer *entry = device->buffers + i;
        if (entry->token == handle.token)
        {
            return entry;
        }
    }
    return NULL;
}


/* EN: See graphics_device_internal.h. Preflight shared retained resource limits.
 * RU: См. graphics_device_internal.h. Проверить общие пределы ресурсов. */
FVM_Result fvm_graphics_device_prepare_storage(FVM_GraphicsDevice *device,
    size_t bytes, DeviceBuffer **out)
{
    unsigned int i;
    if (!device || !bytes || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (device->next_token == TOKEN_MAX)
    {
        return FVM_UNSUPPORTED;
    }
    if (bytes > device->config.byte_limit - device->info.used_bytes ||
        device->info.buffers == device->config.buffer_limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (i = 0; i < device->config.buffer_limit; ++i)
    {
        DeviceBuffer *entry = device->buffers + i;
        if (!entry->token)
        {
            *out = entry;
            return FVM_OK;
        }
    }
    return FVM_ERROR;
}


/* EN/RU: Contract/Договор — graphics_device_internal.h. */
void fvm_graphics_device_publish_storage(FVM_GraphicsDevice *device,
    DeviceBuffer *entry, size_t bytes, FVM_GraphicsHandle *out)
{
    entry->token = ++device->next_token;
    entry->bytes = bytes;
    ++device->info.buffers;
    device->info.used_bytes += (unsigned long)bytes;
    out->owner = device;
    out->token = entry->token;
}


/* EN: Release one live entry; callback does not fail or re-enter the VM.
 * Common-only resources do not enter the provider's buffer callback.
 * RU: Удалить живую запись; callback не падает и не входит в VM.
 * Общие ресурсы не вызывают callback буфера провайдера. */
void fvm_graphics_device_release_storage(FVM_GraphicsDevice *device, DeviceBuffer *entry)
{
    unsigned int slot;
    if (fvm_graphics_target_contains(device, entry->token))
    {
        fvm_graphics_target_drop(device);
    }
    for (slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        if (device->vertex_bindings[slot].handle.token == entry->token)
        {
            memset(&device->vertex_bindings[slot], 0, sizeof(device->vertex_bindings[slot]));
        }
    }
    for (slot = 0; slot < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++slot)
    {
        if (device->texture_bindings[slot] == entry->token)
        {
            device->texture_bindings[slot] = 0;
        }
    }
    if (device->bound_program == entry->token)
    {
        device->bound_program = 0;
    }
    if (entry->local_dispose)
    {
        entry->local_dispose(entry->local);
    }
    else
    {
        device->backend.buffer_dispose(device->state, entry->native);
    }
    device->info.used_bytes -= (unsigned long)entry->bytes;
    --device->info.buffers;
    memset(entry, 0, sizeof(*entry));
}


/* EN: Public contract in graphics_device.h; initialize scalar defaults.
 * RU: Договор в graphics_device.h; установить скалярные умолчания. */
FVM_API FVM_Result fvm_graphics_device_config_init(FVM_GraphicsDeviceConfig *config)
{
    if (!config)
    {
        return FVM_INVALID_ARGUMENT;
    }
    config->struct_size = sizeof(*config);
    config->byte_limit = 32UL * 1024UL * 1024UL;
    config->buffer_limit = 256U;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
static FVM_Result create_device(const FVM_GraphicsDeviceConfig *config,
    const FVM_GraphicsBackend *backend, const FVM_GraphicsPipelineBackend *pipeline,
    const FVM_GraphicsGeometryBackend *geometry, const FVM_GraphicsReferenceDrawBackend *draw,
    void *state, FVM_GraphicsDevice **out)
{
    FVM_GraphicsDevice *device;
    if (!valid_config(config) || !valid_backend(backend) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    device = (FVM_GraphicsDevice *)calloc(1, sizeof(*device));
    if (!device)
    {
        return FVM_OUT_OF_MEMORY;
    }
    device->buffers = (DeviceBuffer *)calloc(config->buffer_limit, sizeof(DeviceBuffer));
    if (!device->buffers)
    {
        free(device);
        return FVM_OUT_OF_MEMORY;
    }
    device->config = *config;
    device->backend = *backend;
    if (pipeline)
    {
        device->pipeline = *pipeline;
    }
    if (geometry)
    {
        device->geometry = *geometry;
    }
    if (draw)
    {
        device->draw = *draw;
    }
    device->state = state;
    device->info.struct_size = sizeof(device->info);
    *out = device;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_create(const FVM_GraphicsDeviceConfig *config,
    const FVM_GraphicsBackend *backend, void *state, FVM_GraphicsDevice **out)
{
    return create_device(config, backend, NULL, NULL, NULL, state, out);
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_create_with_pipeline(const FVM_GraphicsDeviceConfig *config,
    const FVM_GraphicsBackend *backend, const FVM_GraphicsPipelineBackend *pipeline,
    void *state, FVM_GraphicsDevice **out)
{
    if (!pipeline || pipeline->struct_size != sizeof(*pipeline) ||
        pipeline->abi != FVM_GRAPHICS_PIPELINE_ABI || !pipeline->configure_state)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return create_device(config, backend, pipeline, NULL, NULL, state, out);
}


/* EN/RU: Contract/Договор — graphics_vertex.h. */
FVM_API FVM_Result fvm_graphics_device_create_with_geometry(
    const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend,
    const FVM_GraphicsPipelineBackend *pipeline, const FVM_GraphicsGeometryBackend *geometry,
    void *state, FVM_GraphicsDevice **out)
{
    if (!geometry || geometry->struct_size != sizeof(*geometry) ||
        geometry->abi != FVM_GRAPHICS_GEOMETRY_ABI || !geometry->buffer_read ||
        (pipeline && (pipeline->struct_size != sizeof(*pipeline) ||
            pipeline->abi != FVM_GRAPHICS_PIPELINE_ABI || !pipeline->configure_state)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return create_device(config, backend, pipeline, geometry, NULL, state, out);
}


/* EN/RU: Contract/Договор — graphics_draw.h. */
FVM_API FVM_Result fvm_graphics_device_create_with_reference_draw(
    const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend,
    const FVM_GraphicsPipelineBackend *pipeline, const FVM_GraphicsGeometryBackend *geometry,
    const FVM_GraphicsReferenceDrawBackend *draw, void *state, FVM_GraphicsDevice **out)
{
    if (!draw || draw->struct_size != sizeof(*draw) ||
        draw->abi != FVM_GRAPHICS_REFERENCE_DRAW_ABI || !draw->read_back || !draw->replace_back ||
        !geometry || geometry->struct_size != sizeof(*geometry) ||
        geometry->abi != FVM_GRAPHICS_GEOMETRY_ABI || !geometry->buffer_read ||
        (pipeline && (pipeline->struct_size != sizeof(*pipeline) ||
            pipeline->abi != FVM_GRAPHICS_PIPELINE_ABI || !pipeline->configure_state)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return create_device(config, backend, pipeline, geometry, draw, state, out);
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_info(const FVM_GraphicsDevice *device, FVM_GraphicsDeviceInfo *out)
{
    if (!device || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = device->info;
    return FVM_OK;
}


/* EN: Require an active configured device without evaluating absent callbacks.
 * RU: Требовать активное настроенное устройство без обращения к отсутствующим callback. */
FVM_Result fvm_graphics_device_ready_surface(const FVM_GraphicsDevice *device)
{
    if (!device)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return device->info.lost || !device->info.width ? FVM_ERROR : FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_clear(FVM_GraphicsDevice *device, FVM_RasterColor color)
{
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result != FVM_OK)
    {
        return result;
    }
    if (device->target.texture.token)
    {
        return fvm_graphics_target_clear(device, color);
    }
    result = device->backend.clear(device->state, color);
    if (result == FVM_OK)
    {
        fvm_graphics_multisample_clear(device, color);
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_present(FVM_GraphicsDevice *device)
{
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    if (result == FVM_OK)
    {
        result = device->backend.present(device->state);
    }
    if (result == FVM_OK)
    {
        fvm_graphics_target_drop(device);
        device->info.present_id = device->info.present_id == TOKEN_MAX ? 1UL :
            device->info.present_id + 1UL;
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_readback(FVM_GraphicsDevice *device, void *pixels, size_t capacity)
{
    FVM_Result result = fvm_graphics_device_ready_surface(device);
    size_t bytes;
    if (result != FVM_OK)
    {
        return result;
    }
    bytes = (size_t)(device->surface_bytes / 2UL);
    if (!pixels || capacity < bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return device->backend.readback(device->state, pixels, bytes);
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_buffer_create(FVM_GraphicsDevice *device, size_t bytes, FVM_GraphicsHandle *out)
{
    DeviceBuffer *entry;
    FVM_Result result;
    void *native = NULL;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_device_prepare_storage(device, bytes, &entry);
    if (result != FVM_OK)
    {
        return result;
    }
    result = device->backend.buffer_create(device->state, bytes, &native);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!native)
    {
        return FVM_ERROR;
    }
    entry->native = native;
    fvm_graphics_device_publish_storage(device, entry, bytes, out);
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_buffer_upload(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    size_t offset, const void *data, size_t bytes)
{
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    if (!entry || !entry->native || entry->texture.faces || offset > entry->bytes || bytes > entry->bytes - offset || (bytes && !data))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return bytes ? device->backend.buffer_upload(device->state, entry->native, offset, data, bytes) : FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_buffer_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    if (!entry || !entry->native || entry->texture.faces)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_graphics_device_release_storage(device, entry);
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_finish(FVM_GraphicsDevice *device)
{
    if (!device)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return device->info.lost ? FVM_ERROR : device->backend.finish(device->state);
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_lose(FVM_GraphicsDevice *device)
{
    unsigned int i;
    if (!device)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_OK;
    }
    for (i = 0; i < device->config.buffer_limit; ++i)
    {
        DeviceBuffer *entry = device->buffers + i;
        if (entry->token)
        {
            fvm_graphics_device_release_storage(device, entry);
        }
    }
    fvm_graphics_accelerator_drop(device);
    fvm_graphics_target_drop(device);
    device->backend.drop(device->state);
    device->backend.lose(device->state);
    device->bound_program = 0;
    memset(device->vertex_bindings, 0, sizeof(device->vertex_bindings));
    memset(device->texture_bindings, 0, sizeof(device->texture_bindings));
    memset(device->sampler_states, 0, sizeof(device->sampler_states));
    memset(device->vertex_constants, 0, sizeof(device->vertex_constants));
    memset(device->fragment_constants, 0, sizeof(device->fragment_constants));
    device->info.lost = 1;
    device->pipeline_valid = 0;
    fvm_draw_stencil_reset(&device->stencil_state);
    device->info.width = 0;
    device->info.height = 0;
    device->info.used_bytes = 0;
    device->surface_bytes = 0;
    free(device->reference_colors);
    device->reference_colors = NULL;
    device->sample_color_bytes = 0;
    device->reference_sample_count = 0;
    free(device->reference_depth);
    device->reference_depth = NULL;
    device->depth_bytes = 0;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_restore(FVM_GraphicsDevice *device)
{
    FVM_Result result;
    if (!device)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!device->info.lost)
    {
        return FVM_OK;
    }
    result = device->backend.restore(device->state);
    if (result == FVM_OK)
    {
        device->info.lost = 0;
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API void fvm_graphics_device_destroy(FVM_GraphicsDevice *device)
{
    if (device)
    {
        fvm_graphics_device_lose(device);
        device->backend.dispose(device->state);
        free(device->buffers);
        free(device);
    }
}
