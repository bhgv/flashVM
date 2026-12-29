/* Copyright (c) 2026 bhgv
 * EN: Transactional snapshot of the active reference color target.
 * RU: Транзакционный снимок активной эталонной цветовой поверхности.
 */
#include "flashvm/graphics_target.h"
#include "graphics_target_private.h"
#include "graphics_half_private.h"
#include "graphics_multisample_private.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: Contract/Договор — graphics_target.h. */
FVM_API FVM_Result fvm_graphics_device_copy_render_target(FVM_GraphicsDevice *device,
    void *rgba, unsigned int width, unsigned int height, size_t stride,
    size_t capacity, int opaque)
{
    size_t row;
    size_t source_stride;
    size_t source_bytes;
    size_t copied;
    unsigned int source_width;
    unsigned int source_height;
    unsigned int y;
    unsigned char *snapshot;
    unsigned char *destination = (unsigned char *)rgba;
    FVM_Result result;
    if (!device || !rgba || !width || !height || width > FVM_GRAPHICS_DEVICE_MAX_DIM ||
        height > FVM_GRAPHICS_DEVICE_MAX_DIM || (opaque != 0 && opaque != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    row = (size_t)width * 4U;
    /* EN: Bound the last complete row by subtraction; no stride overflow.
     * RU: Ограничить последнюю строку вычитанием, без переполнения stride. */
    if (stride < row || capacity < row || height - 1U > (capacity - row) / stride)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_graphics_device_render_size(device, &source_width, &source_height);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!device->draw.read_back)
    {
        return FVM_UNSUPPORTED;
    }
    source_stride = (size_t)source_width * 4U;
    source_bytes = source_stride * (size_t)source_height;
    /* EN: Validated source is retained by the device; scratch only holds one
     * full snapshot. A partial failed provider read never touches the caller.
     * RU: Проверенная цель удерживается устройством; scratch — один снимок.
     * Частичный ошибочный callback не затрагивает память вызывающего. */
    snapshot = (unsigned char *)malloc(device->target.half_color ? device->target.span.bytes : source_bytes);
    if (!snapshot)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (device->target.half_color)
    {
        size_t offset;
        result = fvm_graphics_texture_read_half(device, device->target.texture, device->target.face,
            0, snapshot, device->target.span.bytes);
        /* EN: Compact forward into the same snapshot after decoding each full texel.
         * RU: Уплотнять вперёд в том же снимке после декодирования всего текселя. */
        for (offset = 0; result == FVM_OK && offset < source_bytes; offset += FVM_REFERENCE_RGBA_BYTES)
        {
            double rgba[4];
            unsigned int lane;
            result = fvm_graphics_half_texel(snapshot + offset * (FVM_GRAPHICS_RGBA16F_BYTES /
                FVM_REFERENCE_RGBA_BYTES), rgba);
            if (result != FVM_OK)
            {
                break;
            }
            for (lane = 0; lane < 4; ++lane)
            {
                const double value = rgba[lane];
                snapshot[offset + lane] = value <= 0.0 ? 0U : value >= 1.0 ? 255U :
                    (unsigned char)(value * 255.0 + 0.5);
            }
        }
    }
    else if (device->target.texture.token)
    {
        result = fvm_graphics_texture_read(device, device->target.texture,
            device->target.face, 0, snapshot, source_bytes);
    }
    else
    {
        result = device->draw.read_back(device->state, snapshot, source_bytes);
    }
    if (result == FVM_OK)
    {
        copied = source_stride < row ? source_stride : row;
        for (y = 0; y < height && y < source_height; ++y)
        {
            unsigned char *line = destination + (size_t)y * stride;
            memcpy(line, snapshot + (size_t)y * source_stride, copied);
            if (opaque)
            {
                size_t x;
                for (x = 3U; x < copied; x += 4U)
                {
                    line[x] = 255U;
                }
            }
        }
    }
    free(snapshot);
    return result;
}
