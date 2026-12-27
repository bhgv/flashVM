/* Copyright (c) 2026 bhgv
 * EN: Common bounded normalized-float-to-byte conversion without allocation.
 * RU: Общее ограниченное преобразование нормированных float в байты без выделения.
 */
#include <float.h>
#include "flashvm/pbj_rgba.h"
#include "pbj_rgba_private.h"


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


/* EN: Quantize one admitted RGB/RGBA sample, with optional alpha.
 * RU: Квантизовать допущенный отсчёт RGB/RGBA с необязательной альфой.
 */
static void rgba_pixel(const float *source, unsigned int channels, int transparent,
    unsigned char *dest)
{
    dest[0] = rgba_byte(source[0]);
    dest[1] = rgba_byte(source[1]);
    dest[2] = rgba_byte(source[2]);
    dest[3] = channels == 4 && transparent ? rgba_byte(source[3]) : 255;
}


/* EN/RU: See pbj_rgba.h. / См. pbj_rgba.h. */
FVM_Result fvm_pbj_float_rgba8(const float *cells, size_t cell_count,
    size_t sample_count, unsigned int channels, int transparent,
    unsigned char *rgba, size_t rgba_count)
{
    size_t i;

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
        rgba_pixel(cells + i * channels, channels, transparent, rgba + i * 4);
    }
    return FVM_OK;
}


/* EN: Check the addressable pixel span, without requiring trailing padding.
 * RU: Проверить доступный диапазон пикселей без требования конечного заполнения.
 */
int pbj_rgba_span(size_t width, size_t height, size_t stride, size_t capacity)
{
    size_t line;

    if (!width || !height || width > (size_t)-1 / 4) {
        return 0;
    }
    line = width * 4;
    return stride >= line && capacity >= line &&
        height - 1 <= (capacity - line) / stride;
}


/* EN: Check packed cell geometry before any multiplication or read.
 * RU: Проверить геометрию упакованных ячеек до умножения или чтения.
 */
static int packed_cells(size_t width, size_t height, unsigned int channels, size_t count)
{
    return width && height && channels && channels <= 4 &&
        width <= (size_t)-1 / height && width * height <= (size_t)-1 / channels &&
        count == width * height * channels && count <= (size_t)-1 / sizeof(float);
}


/* EN/RU: See pbj_rgba.h. / См. pbj_rgba.h. */
FVM_Result fvm_pbj_rgba8_texture(const unsigned char *rgba, size_t rgba_count,
    size_t width, size_t height, size_t stride, unsigned int channels,
    float *cells, size_t cell_count)
{
    size_t y;
    size_t x;
    unsigned int c;
    const unsigned char *row;
    float *out;

    if (!rgba || !cells || !pbj_rgba_span(width, height, stride, rgba_count) ||
        !packed_cells(width, height, channels, cell_count)) {
        return FVM_INVALID_ARGUMENT;
    }
    for (y = 0; y < height; ++y) {
        row = rgba + y * stride;
        out = cells + y * width * channels;
        for (x = 0; x < width; ++x) {
            for (c = 0; c < channels; ++c) {
                out[x * channels + c] = (float)row[x * 4 + c] / 255.0f;
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: See pbj_rgba.h. / См. pbj_rgba.h. */
FVM_Result fvm_pbj_float_rgba8_region(const float *cells, size_t cell_count,
    size_t grid_width, size_t grid_height, unsigned int channels, int transparent,
    const FVM_PbjFilterRegion *region, FVM_RasterSurface *surface, size_t rgba_count)
{
    size_t y;
    size_t x;
    size_t row_cells;
    const float *source;
    unsigned char *dest;

    if (!cells || !surface || !surface->pixels || !region ||
        (channels != 3 && channels != 4) ||
        !packed_cells(grid_width, grid_height, channels, cell_count) ||
        !pbj_rgba_span(surface->width, surface->height, surface->stride, rgba_count)) {
        return FVM_INVALID_ARGUMENT;
    }
    if (!region->width || !region->height) {
        return !region->width && !region->height && !region->source_x &&
            !region->source_y && !region->dest_x && !region->dest_y ?
            FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (region->source_x > grid_width || region->width > grid_width - region->source_x ||
        region->source_y > grid_height || region->height > grid_height - region->source_y ||
        region->dest_x > surface->width || region->width > surface->width - region->dest_x ||
        region->dest_y > surface->height || region->height > surface->height - region->dest_y) {
        return FVM_INVALID_ARGUMENT;
    }

    /* EN: Admit the whole visible region before mutating any row.
     * RU: Принять всю видимую область до изменения первой строки.
     */
    row_cells = (size_t)region->width * channels;
    for (y = 0; y < region->height; ++y) {
        source = cells + (((size_t)region->source_y + y) * grid_width +
            region->source_x) * channels;
        for (x = 0; x < row_cells; ++x) {
            if (!(source[x] >= -FLT_MAX && source[x] <= FLT_MAX)) {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }

    for (y = 0; y < region->height; ++y) {
        source = cells + (((size_t)region->source_y + y) * grid_width +
            region->source_x) * channels;
        dest = surface->pixels + ((size_t)region->dest_y + y) * surface->stride +
            (size_t)region->dest_x * 4;
        for (x = 0; x < region->width; ++x) {
            rgba_pixel(source + x * channels, channels, transparent, dest + x * 4);
        }
    }
    return FVM_OK;
}
