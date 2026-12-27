/* Copyright (c) 2026 bhgv
 * EN: Common bounded device and resource lifetime, independent of provider.
 * RU: Общие пределы устройства и жизнь ресурсов независимо от провайдера.
 */
#include "flashvm/graphics_device.h"
#include <stdlib.h>
#include <string.h>


#define TOKEN_MAX 4294967295UL /* Same nonzero token space on ILP32/LP64 / Единый диапазон. */


/* EN: One active entry owns its opaque provider buffer.
 * RU: Одна активная запись владеет непрозрачным буфером провайдера. */
typedef struct DeviceBuffer
{
    void *native;         /* Provider resource, never returned / Ресурс провайдера. */
    unsigned long token;  /* Valid when native is non-null / Действующий токен. */
    size_t bytes;         /* Retained logical bytes / Удерживаемые байты. */
} DeviceBuffer;


/* EN: Owner-thread device; callback state and table survive until destruction.
 * RU: Устройство потока владельца; state и таблица живут до удаления. */
struct FVM_GraphicsDevice
{
    FVM_GraphicsDeviceConfig config; /* Copied bounds / Скопированные пределы. */
    FVM_GraphicsBackend backend;     /* Copied callbacks / Скопированные callback. */
    void *state;                     /* Transferred provider state / Переданный state. */
    DeviceBuffer *buffers;           /* Fixed table, owned / Собственная таблица. */
    FVM_GraphicsDeviceInfo info;     /* Published scalar snapshot / Снимок. */
    unsigned long next_token;        /* Zero until first creation / Последний токен. */
    unsigned long surface_bytes;     /* Two surfaces included in used_bytes / Две поверхности. */
};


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
static DeviceBuffer *lookup(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    unsigned int i;
    if (!device || handle.owner != device || !handle.token || device->info.lost)
    {
        return NULL;
    }
    for (i = 0; i < device->config.buffer_limit; ++i)
    {
        DeviceBuffer *entry = device->buffers + i;
        if (entry->native && entry->token == handle.token)
        {
            return entry;
        }
    }
    return NULL;
}


/* EN: Release one live entry; callback does not fail or re-enter the VM.
 * RU: Удалить живую запись; callback не падает и не входит в VM. */
static void release_buffer(FVM_GraphicsDevice *device, DeviceBuffer *entry)
{
    device->backend.buffer_dispose(device->state, entry->native);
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
FVM_API FVM_Result fvm_graphics_device_create(const FVM_GraphicsDeviceConfig *config,
    const FVM_GraphicsBackend *backend, void *state, FVM_GraphicsDevice **out)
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
    device->state = state;
    device->info.struct_size = sizeof(device->info);
    *out = device;
    return FVM_OK;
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


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_configure(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height)
{
    unsigned long bytes;
    unsigned long retained;
    FVM_Result result;
    if (!device || !width || !height || width > FVM_GRAPHICS_DEVICE_MAX_DIM ||
        height > FVM_GRAPHICS_DEVICE_MAX_DIM)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    bytes = (unsigned long)width * height * 8UL;
    retained = device->info.used_bytes - device->surface_bytes;
    if (bytes > device->config.byte_limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = device->backend.configure(device->state, width, height);
    if (result == FVM_OK)
    {
        device->info.width = width;
        device->info.height = height;
        device->surface_bytes = bytes;
        device->info.used_bytes = retained + bytes;
    }
    return result;
}


/* EN: Require an active configured device without evaluating absent callbacks.
 * RU: Требовать активное настроенное устройство без обращения к отсутствующим callback. */
static FVM_Result ready_surface(const FVM_GraphicsDevice *device)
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
    FVM_Result result = ready_surface(device);
    return result == FVM_OK ? device->backend.clear(device->state, color) : result;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_present(FVM_GraphicsDevice *device)
{
    FVM_Result result = ready_surface(device);
    if (result == FVM_OK)
    {
        result = device->backend.present(device->state);
    }
    if (result == FVM_OK)
    {
        device->info.present_id = device->info.present_id == TOKEN_MAX ? 1UL :
            device->info.present_id + 1UL;
    }
    return result;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_readback(FVM_GraphicsDevice *device, void *pixels, size_t capacity)
{
    FVM_Result result = ready_surface(device);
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
    unsigned int i;
    FVM_Result result;
    void *native = NULL;
    if (!device || !out || !bytes)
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
        if (!entry->native)
        {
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
            entry->token = ++device->next_token;
            entry->bytes = bytes;
            ++device->info.buffers;
            device->info.used_bytes += (unsigned long)bytes;
            out->owner = device;
            out->token = entry->token;
            return FVM_OK;
        }
    }
    return FVM_ERROR;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_buffer_upload(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle,
    size_t offset, const void *data, size_t bytes)
{
    DeviceBuffer *entry = lookup(device, handle);
    if (!entry || offset > entry->bytes || bytes > entry->bytes - offset || (bytes && !data))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return bytes ? device->backend.buffer_upload(device->state, entry->native, offset, data, bytes) : FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_buffer_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle)
{
    DeviceBuffer *entry = lookup(device, handle);
    if (!entry)
    {
        return FVM_INVALID_ARGUMENT;
    }
    release_buffer(device, entry);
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
        if (entry->native)
        {
            release_buffer(device, entry);
        }
    }
    device->backend.drop(device->state);
    device->backend.lose(device->state);
    device->info.lost = 1;
    device->info.width = 0;
    device->info.height = 0;
    device->info.used_bytes = 0;
    device->surface_bytes = 0;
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


/* EN: Validate a single immutable command without changing device/provider state.
 * RU: Проверить одну неизменяемую команду без изменения устройства/провайдера. */
static FVM_Result validate_command(FVM_GraphicsDevice *device, const FVM_GraphicsCommand *command)
{
    const FVM_GraphicsUpload *upload;
    DeviceBuffer *entry;
    if (command->struct_size != sizeof(*command))
    {
        return FVM_INVALID_ARGUMENT;
    }
    switch (command->kind)
    {
    case FVM_GRAPHICS_COMMAND_CLEAR:
    case FVM_GRAPHICS_COMMAND_PRESENT:
        return ready_surface(device);
    case FVM_GRAPHICS_COMMAND_FINISH:
        return FVM_OK;
    case FVM_GRAPHICS_COMMAND_UPLOAD:
        upload = &command->args.upload;
        entry = lookup(device, upload->handle);
        if (!entry || upload->offset > entry->bytes || upload->bytes > entry->bytes - upload->offset ||
            (upload->bytes && !upload->data))
        {
            return FVM_INVALID_ARGUMENT;
        }
        return FVM_OK;
    default:
        return FVM_INVALID_ARGUMENT;
    }
}


/* EN: Dispatch a validated command through existing single-operation handlers.
 * RU: Передать проверенную команду существующим обработчикам операций. */
static FVM_Result execute_command(FVM_GraphicsDevice *device, const FVM_GraphicsCommand *command)
{
    const FVM_GraphicsUpload *upload;
    switch (command->kind)
    {
    case FVM_GRAPHICS_COMMAND_CLEAR:
        return fvm_graphics_device_clear(device, command->args.color);
    case FVM_GRAPHICS_COMMAND_PRESENT:
        return fvm_graphics_device_present(device);
    case FVM_GRAPHICS_COMMAND_FINISH:
        return fvm_graphics_device_finish(device);
    case FVM_GRAPHICS_COMMAND_UPLOAD:
        upload = &command->args.upload;
        return fvm_graphics_buffer_upload(device, upload->handle, upload->offset, upload->data, upload->bytes);
    default:
        return FVM_INVALID_ARGUMENT;
    }
}


/* EN/RU: Contract/Договор — graphics_device.h. */
FVM_API FVM_Result fvm_graphics_device_submit(FVM_GraphicsDevice *device,
    const FVM_GraphicsCommand *commands, size_t count, size_t *completed)
{
    size_t i;
    FVM_Result result = FVM_OK;
    if (!device || (count && !commands) || count > FVM_GRAPHICS_MAX_COMMANDS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    for (i = 0; i < count; ++i)
    {
        result = validate_command(device, commands + i);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    for (i = 0; i < count; ++i)
    {
        result = execute_command(device, commands + i);
        if (result != FVM_OK)
        {
            break;
        }
    }
    if (completed)
    {
        *completed = i;
    }
    return result;
}
