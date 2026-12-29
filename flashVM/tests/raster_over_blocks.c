/* Copyright (c) 2026 bhgv
 * EN: Compare clipped, padded and overlapping RGBA blits with the scalar blender.
 * RU: Сверить отсечение, отступы и пересечения RGBA с попиксельным смешиванием.
 */
#include "../src/render/raster_blit.h"
#include <stdio.h>
#include <string.h>

#define ROWS 5U /* Include clipped top and bottom rows. */
#define STRIDE 293U /* Keep even aligned rows from sharing the same alignment. */
#define STORAGE (STRIDE * ROWS + 16U) /* Guard bytes before and after the pixels. */


/* EN: Blend in source order using independent clipping at each pixel.
 * RU: Наложить в порядке обхода источника с отдельным отсечением каждого пикселя. */
static void reference(FVM_RasterSurface *dst, const FVM_RasterSurface *src, int x, int y)
{
    int i, j;
    for (j = 0; j < (int)src->height; ++j)
    {
        for (i = 0; i < (int)src->width; ++i)
        {
            if (i + x >= 0 && i + x < (int)dst->width && j + y >= 0 && j + y < (int)dst->height)
            {
                fvm_raster_over_pixel(dst->pixels + (j + y) * dst->stride + (i + x) * 4,
                    src->pixels + j * src->stride + i * 4);
            }
        }
    }
}


/* EN: Exercise both extremes, every exceptional alpha lane and arbitrary colors.
 * RU: Проверить крайние значения, каждую особую позицию альфы и произвольные цвета. */
static int compare(unsigned width, int x, int y, unsigned pattern, int shared)
{
    unsigned char src[STORAGE], dst[STORAGE], expected[STORAGE];
    FVM_RasterSurface from, target, oracle, input;
    unsigned i, j;
    for (i = 0; i < STORAGE; ++i)
    {
        src[i] = (unsigned char)(i * 131 + i / 13);
        dst[i] = (unsigned char)(i * 73 + i / 7);
    }
    target.width = 69;
    target.height = ROWS;
    target.stride = STRIDE;
    target.pixels = dst + 3;
    from = target;
    from.width = width;
    from.pixels = shared ? target.pixels : src + 1;
    for (j = 0; j < ROWS; ++j)
    {
        for (i = 0; i < width; ++i)
        {
            unsigned char *a = from.pixels + j * STRIDE + i * 4 + 3;
            if (pattern < 34)
            {
                *a = (pattern % 2) ? 255 : 0;
                if (pattern >= 2 && i % 16 == pattern / 2 - 1)
                {
                    *a = (unsigned char)(1 + j * 57);
                }
            }
            else if (pattern == 34)
            {
                *a = (i % 2) ? 255 : 0;
            }
        }
    }
    memcpy(expected, dst, STORAGE);
    oracle = target;
    oracle.pixels = expected + 3;
    input = from;
    if (shared)
    {
        input.pixels = oracle.pixels;
    }
    reference(&oracle, &input, x, y);
    fvm_raster_over(&target, &from, x, y);
    if (memcmp(expected, dst, STORAGE) != 0)
    {
        fprintf(stderr, "width=%u x=%d y=%d pattern=%u shared=%d\n", width, x, y, pattern, shared);
        return 0;
    }
    return 1;
}


/* EN: Cover all tails, whole blocks and both directions of in-place movement.
 * RU: Проверить все остатки, целые блоки и оба направления сдвига на месте. */
int main(void)
{
    unsigned width, pattern;
    for (width = 1; width <= 69; ++width)
    {
        for (pattern = 0; pattern < 36; ++pattern)
        {
            if (!compare(width, 0, 0, pattern, 0) || !compare(width, -3, 1, pattern, 0) ||
                !compare(width, 5, -2, pattern, 0) || !compare(width, 1, 0, pattern, 1) ||
                !compare(width, -2, 0, pattern, 1) || !compare(width, 17, 0, pattern, 1))
            {
                return 1;
            }
        }
    }
    puts("PASS RGBA blocks match the scalar blender including clipped and overlapping rows");
    return 0;
}
