/* Copyright (c) 2026 bhgv
 * EN: Common bounded normalized-float-to-byte conversion without allocation.
 * RU: Общее ограниченное преобразование нормированных float в байты без выделения.
 */
#include <float.h>
#include "flashvm/pbj_rgba.h"


/* EN: Quantize one admitted finite channel.
 * RU: Квантизовать один допущенный конечный канал.
 */
static unsigned char rgba_byte(float value)
{
    if (value <= 0.0f) {
        return 0;
    }
    if (value >= 1.0f) {
        return 255;
    }
    return (unsigned char)((double)value * 255.0 + 0.5);
}


/* EN/RU: See pbj_rgba.h. / См. pbj_rgba.h. */
FVM_Result fvm_pbj_float_rgba8(const float *cells, size_t cell_count,
    size_t sample_count, unsigned int channels, int transparent,
    unsigned char *rgba, size_t rgba_count)
{
    size_t i;
    size_t src;
    size_t dst;

    if (cells == NULL || rgba == NULL || sample_count == 0 ||
        (channels != 3 && channels != 4) ||
        sample_count > (size_t)-1 / 4 ||
        cell_count != sample_count * channels ||
        cell_count > (size_t)-1 / sizeof(float) ||
        rgba_count != sample_count * 4) {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Check even the ignored alpha before writing any destination byte.
     * RU: Проверить даже игнорируемую альфу до записи байта назначения. */
    for (i = 0; i < cell_count; ++i) {
        if (!(cells[i] >= -FLT_MAX && cells[i] <= FLT_MAX)) {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (i = 0; i < sample_count; ++i) {
        src = i * channels;
        dst = i * 4;
        rgba[dst] = rgba_byte(cells[src]);
        rgba[dst + 1] = rgba_byte(cells[src + 1]);
        rgba[dst + 2] = rgba_byte(cells[src + 2]);
        rgba[dst + 3] = channels == 4 && transparent ? rgba_byte(cells[src + 3]) : 255;
    }
    return FVM_OK;
}
