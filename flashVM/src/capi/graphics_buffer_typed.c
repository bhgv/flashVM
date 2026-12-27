/* Copyright (c) 2026 bhgv
 * EN: Validate geometry-buffer layouts and ranges through the shared token table.
 * RU: Проверять разметку и диапазоны геометрии через общую таблицу токенов.
 */
#include "graphics_device_internal.h"


/* EN: Compute the packed stride for the supported closed layout.
 * Return zero for untyped/invalid input.
 * RU: Вычислить плотный шаг для известной разметки.
 * Ноль для RAW или неверного входа. */
static size_t layout_stride(FVM_GraphicsBufferKind kind, unsigned int components)
{
    if (kind == FVM_GRAPHICS_BUFFER_VERTEX_F32 && components &&
        components <= FVM_GRAPHICS_VERTEX_MAX_COMPONENTS)
    {
        return (size_t)components * 4U;
    }
    return kind == FVM_GRAPHICS_BUFFER_INDEX_U16 && components == 1U ? 2U : 0U;
}


/* EN/RU: Contract/Договор — graphics_buffer.h. */
FVM_API FVM_Result fvm_graphics_buffer_create_typed(FVM_GraphicsDevice *device,
    FVM_GraphicsBufferKind kind, size_t count, unsigned int components, FVM_GraphicsHandle *out)
{
    const size_t stride = layout_stride(kind, components);
    FVM_GraphicsHandle handle;
    DeviceBuffer *entry;
    FVM_Result result;
    if (!device || !out || !count || !stride ||
        count > FVM_GRAPHICS_DEVICE_MAX_BYTES / stride)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_buffer_create(device, count * stride, &handle);
    if (result != FVM_OK)
    {
        return result;
    }
    entry = fvm_graphics_device_lookup(device, handle);
    /* EN: The successful common creator has installed the entry; no callback
     * or allocation occurs while we publish its immutable layout.
     * RU: Общий create уже установил запись; при публикации разметки нет
     * callback или выделений. */
    if (!entry)
    {
        return FVM_ERROR;
    }
    entry->kind = kind;
    entry->elements = count;
    entry->components = components;
    entry->stride = stride;
    *out = handle;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_buffer.h. */
FVM_API FVM_Result fvm_graphics_buffer_info(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsBufferInfo *out)
{
    const DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    if (!entry || !entry->native || entry->texture.faces || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->kind = entry->kind;
    out->elements = entry->elements;
    out->components = entry->components;
    out->stride = entry->stride;
    out->bytes = entry->bytes;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_buffer.h. */
FVM_API FVM_Result fvm_graphics_buffer_upload_elements(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, size_t start, size_t count, const void *data, size_t bytes)
{
    const DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    if (!entry || !entry->native || !entry->stride || start > entry->elements ||
        count > entry->elements - start || bytes != count * entry->stride ||
        (bytes && !data))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_graphics_buffer_upload(device, handle, start * entry->stride, data, bytes);
}
