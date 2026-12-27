/* Copyright (c) 2026 bhgv
 * EN: Test common normalized RGBA conversion, exact capacities and rollback.
 * RU: Проверить общее преобразование RGBA, точные ёмкости и откат.
 */
#include <float.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "flashvm/pbj_rgba.h"


/* EN: Report one failure without aborting. / RU: Сообщить ошибку без abort. */
static int check(int ok, const char *reason)
{
    if (!ok) {
        fprintf(stderr, "PBJ RGBA: %s\n", reason);
    }
    return ok;
}


/* EN: Test pitched inputs and clipped atomic output using sentinels.
 * RU: Проверить вход со строковым шагом и атомарный отсечённый выход
 * через контрольные значения.
 */
static int strided_regions(void)
{
    const unsigned char pixels[18] = {
        255, 0, 128, 64, 0, 255, 32, 255, 99, 98,
        16, 32, 48, 0, 255, 128, 0, 255
    };
    float cells[16];
    float tile[18] = {0, 0, 0, 1, 0, 0, 0, 1, 0,
                     0, 0, 0, 0, 0, 1, 1, 1, 1};
    unsigned char dest[34];
    unsigned char expected[34];
    unsigned char previous[34];
    FVM_RasterSurface surface;
    FVM_PbjFilterRegion region = {1, 0, 0, 0, 2, 2};
    FVM_PbjFilterRegion empty = {0, 0, 0, 0, 0, 0};
    uint32_t bits = 0x7fc00000UL;
    float nan;
    unsigned int channels;
    size_t i;
    size_t j;
    int ok = 1;

    surface.pixels = dest;
    surface.width = 3;
    surface.height = 2;
    surface.stride = 17;
    for (channels = 1; channels <= 4; ++channels) {
        for (i = 0; i < 16; ++i) {
            cells[i] = -1;
        }
        ok = check(fvm_pbj_rgba8_texture(pixels, sizeof(pixels), 2, 2, 10,
                   channels, cells, 4 * channels) == FVM_OK,
                   "pitched texture admission") && ok;
        for (i = 0; i < 4; ++i) {
            for (j = 0; j < channels; ++j) {
                ok = check(cells[i * channels + j] ==
                           (float)pixels[(i / 2) * 10 + (i % 2) * 4 + j] / 255.0f,
                           "pitched normalized channel") && ok;
            }
        }
        if (channels < 4) {
            ok = check(cells[4 * channels] == -1, "texture output tail untouched") && ok;
        }
    }
    cells[0] = -1;
    ok = check(fvm_pbj_rgba8_texture(pixels, 17, 2, 2, 10, 4, cells, 16) ==
               FVM_INVALID_ARGUMENT && cells[0] == -1, "short input rollback") && ok;
    ok = check(fvm_pbj_rgba8_texture(pixels, 18, 2, 2, 7, 4, cells, 16) ==
               FVM_INVALID_ARGUMENT && cells[0] == -1, "short stride rollback") && ok;
    ok = check(fvm_pbj_rgba8_texture(pixels, 18, (size_t)-1, 2, (size_t)-1,
               4, cells, 16) == FVM_INVALID_ARGUMENT && cells[0] == -1,
               "input extent overflow") && ok;
    ok = check(fvm_pbj_rgba8_texture(pixels, 18, 2, 2, 10, 4, cells, 15) ==
               FVM_INVALID_ARGUMENT && cells[0] == -1, "texture cell count") && ok;

    memset(dest, 0xa5, sizeof(dest));
    memcpy(expected, dest, sizeof(dest));
    expected[0] = 255; expected[1] = 0; expected[2] = 0; expected[3] = 255;
    expected[4] = 0; expected[5] = 255; expected[6] = 0; expected[7] = 255;
    expected[17] = 0; expected[18] = 0; expected[19] = 255; expected[20] = 255;
    expected[21] = 255; expected[22] = 255; expected[23] = 255; expected[24] = 255;
    ok = check(fvm_pbj_float_rgba8_region(tile, 18, 3, 2, 3, 1,
               &region, &surface, 29) == FVM_OK && memcmp(dest, expected, sizeof(dest)) == 0,
               "clipped RGB, untouched pixels and padding") && ok;
    memcpy(previous, dest, sizeof(dest));
    ok = check(fvm_pbj_float_rgba8_region(tile, 18, 3, 2, 3, 1,
               &empty, &surface, 29) == FVM_OK && memcmp(dest, previous, sizeof(dest)) == 0,
               "canonical empty region") && ok;
    ok = check(fvm_pbj_float_rgba8_region(tile, 18, 3, 2, 3, 1,
               &region, &surface, 28) == FVM_INVALID_ARGUMENT &&
               memcmp(dest, previous, sizeof(dest)) == 0, "short region destination") && ok;
    region.source_x = 2;
    ok = check(fvm_pbj_float_rgba8_region(tile, 18, 3, 2, 3, 1,
               &region, &surface, 29) == FVM_INVALID_ARGUMENT &&
               memcmp(dest, previous, sizeof(dest)) == 0, "out-of-grid rectangle") && ok;
    region.source_x = 1;
    region.dest_y = 1;
    ok = check(fvm_pbj_float_rgba8_region(tile, 18, 3, 2, 3, 1,
               &region, &surface, 29) == FVM_INVALID_ARGUMENT &&
               memcmp(dest, previous, sizeof(dest)) == 0, "out-of-target rectangle") && ok;
    region.dest_y = 0;
    /* EN: Nonfinite hidden samples are not converted. A visible nonfinite
     * final cell rejects even a multi-row copy before the first write.
     * RU: Скрытые неконечные отсчёты не преобразуются. Видимая неконечная
     * последняя ячейка отклоняет весь многострочный вывод до первой записи.
     */
    if (sizeof(nan) == sizeof(bits)) {
        memcpy(&nan, &bits, sizeof(nan));
        if (!(nan >= -FLT_MAX && nan <= FLT_MAX)) {
            tile[0] = nan;
            ok = check(fvm_pbj_float_rgba8_region(tile, 18, 3, 2, 3, 1,
                       &region, &surface, 29) == FVM_OK &&
                       memcmp(dest, previous, sizeof(dest)) == 0, "hidden nonfinite cell") && ok;
            tile[3] = 0;
            tile[17] = nan;
            ok = check(fvm_pbj_float_rgba8_region(tile, 18, 3, 2, 3, 1,
                       &region, &surface, 29) == FVM_INVALID_ARGUMENT &&
                       memcmp(dest, previous, sizeof(dest)) == 0, "last cell atomic rollback") && ok;
        }
    }
    region.source_x = 0; region.source_y = 0; region.dest_x = 1; region.dest_y = 1;
    region.width = 2; region.height = 1;
    ok = check(fvm_pbj_float_rgba8_region(cells + 8, 8, 2, 1, 4, 1,
               &region, &surface, 29) == FVM_OK && memcmp(dest + 21, pixels + 10, 8) == 0,
               "pitched RGBA round trip") && ok;
    return ok;
}


/* EN: Validate all supported target layouts and fail before first write.
 * RU: Проверить форматы цели и отказ до первой записи.
 */
int main(void)
{
    float rgb[6] = {1.0f, 0.0f, 1.0f, -0.5f, 0.5f, 2.0f};
    float rgba[8] = {0.0f, 1.0f, 0.5f, 0.5f, 0.25f, 0.75f, 1.2f, -1.0f};
    unsigned char out[8];
    const unsigned char expected_rgb[8] = {255, 0, 255, 255, 0, 128, 255, 255};
    const unsigned char expected_rgba[8] = {0, 255, 128, 128, 64, 191, 255, 0};
    const unsigned char opaque[8] = {0, 255, 128, 255, 64, 191, 255, 255};
    int ok;
    uint32_t bits;
    float test;

    ok = check(fvm_pbj_float_rgba8(rgb, 6, 2, 3, 1, out, 8) == FVM_OK &&
               memcmp(out, expected_rgb, 8) == 0, "RGB with alpha 255");
    ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 4, 1, out, 8) == FVM_OK &&
               memcmp(out, expected_rgba, 8) == 0, "RGBA and clipping") && ok;
    ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 4, 0, out, 8) == FVM_OK &&
               memcmp(out, opaque, 8) == 0, "opaque target") && ok;
    ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 2, 1, out, 8) == FVM_INVALID_ARGUMENT &&
               memcmp(out, opaque, 8) == 0, "unsupported arity") && ok;
    ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 4, 1, out, 7) == FVM_INVALID_ARGUMENT &&
               memcmp(out, opaque, 8) == 0, "invalid capacity") && ok;
    ok = check(fvm_pbj_float_rgba8(rgba, 8, (size_t)-1, 4, 1, out, 8) ==
               FVM_INVALID_ARGUMENT && memcmp(out, opaque, 8) == 0,
               "overflow rejected") && ok;
    /* EN: Exercise nonfinite rejection on IEEE binary32 hosts.
     * RU: Проверить отказ неконечных значений на хостах IEEE binary32. */
    if (sizeof(test) == sizeof(bits)) {
        bits = 0x3f800000UL;
        memcpy(&test, &bits, sizeof(bits));
        if (test == 1.0f) {
            bits = 0x7fc00000UL;
            memcpy(&rgba[7], &bits, sizeof(bits));
            ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 4, 0, out, 8) ==
                       FVM_INVALID_ARGUMENT && memcmp(out, opaque, 8) == 0,
                       "nonfinite ignored alpha rejected before write") && ok;
        }
    }
    ok = strided_regions() && ok;
    if (ok) {
        puts("PBJ RGBA8 packed/pitched conversion and region rollback passed");
    }
    return ok ? 0 : 1;
}
