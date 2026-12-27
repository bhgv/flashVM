/* Copyright (c) 2026 bhgv
 * EN: Validate typed vertex bindings and decode provider storage for AGAL.
 * RU: Проверять привязки вершин и декодировать хранилище провайдера для AGAL.
 */
#include "graphics_device_internal.h"
#include <float.h>
#include <limits.h>
#include <string.h>


/* EN: Return format width in 32-bit words, zero for invalid/unbind.
 * RU: Ширина формата в 32-битных словах, ноль для ошибки/отвязки. */
static unsigned int format_words(FVM_GraphicsVertexFormat format)
{
    if (format >= FVM_GRAPHICS_VERTEX_FLOAT_1 && format <= FVM_GRAPHICS_VERTEX_FLOAT_4)
    {
        return (unsigned int)format;
    }
    return format == FVM_GRAPHICS_VERTEX_BYTES_4 ? 1U : 0U;
}


/* EN/RU: Contract/Договор — graphics_vertex.h. */
FVM_API FVM_Result fvm_graphics_buffer_read_elements(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, size_t start, size_t count, void *dst, size_t bytes)
{
    const DeviceBuffer *entry = fvm_graphics_device_lookup(device, handle);
    if (!entry || !entry->native || !entry->stride || start > entry->elements ||
        count > entry->elements - start || bytes != count * entry->stride || (bytes && !dst))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!bytes)
    {
        return FVM_OK;
    }
    if (!device->geometry.buffer_read)
    {
        return FVM_UNSUPPORTED;
    }
    return device->geometry.buffer_read(device->state, entry->native,
        start * entry->stride, dst, bytes);
}


/* EN/RU: Contract/Договор — graphics_vertex.h. */
FVM_API FVM_Result fvm_graphics_vertex_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle handle, unsigned int offset, FVM_GraphicsVertexFormat format)
{
    const DeviceBuffer *entry;
    unsigned int words = format_words(format);
    FVM_GraphicsVertexBinding *binding;
    if (!device || slot >= FVM_GRAPHICS_AGAL_ATTRIBUTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    binding = device->vertex_bindings + slot;
    if (!handle.owner && !handle.token && !offset && format == FVM_GRAPHICS_VERTEX_NONE)
    {
        memset(binding, 0, sizeof(*binding));
        return FVM_OK;
    }
    entry = fvm_graphics_device_lookup(device, handle);
    if (!entry || !entry->native || entry->kind != FVM_GRAPHICS_BUFFER_VERTEX_F32 ||
        !words || offset > entry->components || words > entry->components - offset)
    {
        return FVM_INVALID_ARGUMENT;
    }
    binding->struct_size = sizeof(*binding);
    binding->handle = handle;
    binding->offset = offset;
    binding->format = format;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_vertex.h. */
FVM_API FVM_Result fvm_graphics_vertex_get_binding(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsVertexBinding *out)
{
    if (!device || !out || out->struct_size != sizeof(*out) ||
        slot >= FVM_GRAPHICS_AGAL_ATTRIBUTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    if (!device->vertex_bindings[slot].handle.token)
    {
        return FVM_NOT_FOUND;
    }
    *out = device->vertex_bindings[slot];
    return FVM_OK;
}


/* EN: Identify supported float representation using a known binary32 value.
 * Return 1 (little), -1 (big) or 0 (unsupported, no decode).
 * RU: Определить представление float по известному binary32.
 * 1 (little), -1 (big), 0 (не поддержано, без декодирования). */
static int float_order(void)
{
    const float one = 1.0f;
    const unsigned char little[] = {0, 0, 128, 63};
    const unsigned char big[] = {63, 128, 0, 0};
    if (CHAR_BIT != 8 || sizeof(one) != 4 || FLT_RADIX != 2 ||
        FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128)
    {
        return 0;
    }
    if (memcmp(&one, little, sizeof(little)) == 0)
    {
        return 1;
    }
    return memcmp(&one, big, sizeof(big)) == 0 ? -1 : 0;
}


/* EN: Copy exact float bits from the wire into dst for the admitted order.
 * RU: Копировать точные биты float из wire в dst с проверенным порядком. */
static void decode_float(const unsigned char *wire, int order, float *dst)
{
    unsigned char ordered[4];
    unsigned int i;
    for (i = 0; i < 4; ++i)
    {
        ordered[i] = wire[order > 0 ? i : 3U - i];
    }
    memcpy(dst, ordered, sizeof(ordered));
}


/* EN: Fetch one checked attribute into a private four-lane result.
 * Range and format were validated before the first provider call; propagate
 * provider errors and unsupported float layout without publishing any lane.
 * RU: Читать один проверенный атрибут в закрытый четырёхкомпонентный результат.
 * Диапазон/формат проверены до первого callback; ошибки провайдера и неподдержанный
 * float передаются без публикации компонент. */
static FVM_Result fetch(FVM_GraphicsDevice *device, const FVM_GraphicsVertexBinding *binding,
    size_t vertex, int order, float *dst)
{
    const DeviceBuffer *entry = fvm_graphics_device_lookup(device, binding->handle);
    unsigned char wire[16];
    unsigned int words = format_words(binding->format);
    unsigned int i;
    FVM_Result result = device->geometry.buffer_read(device->state, entry->native,
        vertex * entry->stride + (size_t)binding->offset * 4U, wire, words * 4U);
    if (result != FVM_OK)
    {
        return result;
    }
    if (binding->format == FVM_GRAPHICS_VERTEX_BYTES_4)
    {
        for (i = 0; i < 4; ++i)
        {
            dst[i] = (float)wire[i] / 255.0f;
        }
    }
    else
    {
        for (i = 0; i < words; ++i)
        {
            decode_float(wire + i * 4U, order, dst + i);
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_vertex.h. */
FVM_API FVM_Result fvm_graphics_vertex_read(FVM_GraphicsDevice *device,
    size_t vertex, unsigned int mask, FVM_GraphicsShaderInputs *out)
{
    float attributes[FVM_GRAPHICS_AGAL_ATTRIBUTES][4];
    unsigned int slot;
    int order = 0;
    if (!device || !out || out->struct_size != sizeof(*out) || (mask & ~FVM_GRAPHICS_VERTEX_MASK))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (device->info.lost)
    {
        return FVM_ERROR;
    }
    /* EN: Preflight every selected slot before reading any provider bytes.
     * RU: Проверить все выбранные слоты до чтения байтов провайдера. */
    for (slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        if (mask & (1U << slot))
        {
            const FVM_GraphicsVertexBinding *binding = device->vertex_bindings + slot;
            const DeviceBuffer *entry = fvm_graphics_device_lookup(device, binding->handle);
            if (!entry || !entry->native)
            {
                return FVM_NOT_FOUND;
            }
            if (vertex >= entry->elements)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (binding->format != FVM_GRAPHICS_VERTEX_BYTES_4 && !order)
            {
                order = float_order();
                if (!order)
                {
                    return FVM_UNSUPPORTED;
                }
            }
        }
    }
    if (mask && !device->geometry.buffer_read)
    {
        return FVM_UNSUPPORTED;
    }
    for (slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        FVM_Result result;
        attributes[slot][0] = 0.0f;
        attributes[slot][1] = 0.0f;
        attributes[slot][2] = 0.0f;
        attributes[slot][3] = 1.0f;
        if (mask & (1U << slot))
        {
            result = fetch(device, device->vertex_bindings + slot, vertex, order, attributes[slot]);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    memcpy(out->attributes, attributes, sizeof(attributes));
    return FVM_OK;
}
