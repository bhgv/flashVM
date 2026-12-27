/* Copyright (c) 2026 bhgv
 * EN: Validate and submit native command records through the common C handlers.
 * RU: Проверять и исполнять нативные команды через общие C-обработчики.
 */
#include "graphics_device_internal.h"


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
        return fvm_graphics_device_ready_surface(device);
    case FVM_GRAPHICS_COMMAND_FINISH:
        return FVM_OK;
    case FVM_GRAPHICS_COMMAND_UPLOAD:
        upload = &command->args.upload;
        entry = fvm_graphics_device_lookup(device, upload->handle);
        if (!entry || !entry->native || entry->texture.faces || upload->offset > entry->bytes || upload->bytes > entry->bytes - upload->offset ||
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
