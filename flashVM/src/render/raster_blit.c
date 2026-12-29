/* Copyright (c) 2026 bhgv
 * EN: Native pixel compositor for frozen FlashVM render layers.
 * RU: Нативная композиция пикселей замороженных слоёв FlashVM.
 */
#include "raster_blit.h"
#include "../../ports/raster_over_blocks.h"
#include <stdint.h>
#include <string.h>

#define FVM_BLIT_SCALE_BITS 16U /* Fraction bits for the screen-bounded sampling step. */


/* EN: Blend one straight-alpha source onto a destination pixel.
 * RU: Наложить один пиксель с прямой альфой на пиксель назначения. */
void fvm_raster_over_pixel(unsigned char *dst, const unsigned char *src)
{
    unsigned alpha = src[3];
    if (alpha == 255)
    {
        memcpy(dst, src, 4);
    }
    else if (alpha)
    {
        unsigned base = dst[3] * (255 - alpha);
        unsigned total = alpha * 255 + base;
        unsigned channel;
        for (channel = 0; channel < 3; ++channel)
        {
            dst[channel] = (unsigned char)((src[channel] * alpha * 255 + dst[channel] * base + total / 2) / total);
        }
        dst[3] = (unsigned char)((total + 127) / 255);
    }
}

/* EN/RU: See raster_blit.h. / См. raster_blit.h. */
void fvm_raster_over(FVM_RasterSurface *dst, const FVM_RasterSurface *src, int x, int y)
{
    int left = x > 0 ? x : 0;
    int top = y > 0 ? y : 0;
    int right = x + (int)src->width < (int)dst->width ? x + (int)src->width : (int)dst->width;
    int bottom = y + (int)src->height < (int)dst->height ? y + (int)src->height : (int)dst->height;
    int row, column;
    if (left >= right || top >= bottom)
    {
        return;
    }
    for (row = top; row < bottom; ++row)
    {
        unsigned char *d = dst->pixels + row * dst->stride + left * 4;
        const unsigned char *p = src->pixels + (row - y) * src->stride + (left - x) * 4;
        column = left;
        /* EN: Retain left-to-right semantics for overlapping spans in the same row.
         * RU: При пересечении участков строки сохранить порядок обработки слева направо. */
        if ((uintptr_t)d - (uintptr_t)p >= FVM_OVER_BLOCK_PIXELS * 4 &&
            (uintptr_t)p - (uintptr_t)d >= FVM_OVER_BLOCK_PIXELS * 4)
        {
            while ((unsigned)(right - column) >= FVM_OVER_BLOCK_PIXELS)
            {
                if (!fvm_port_over_block(d, p))
                {
                    unsigned i;
                    for (i = 0; i < FVM_OVER_BLOCK_PIXELS; ++i)
                    {
                        fvm_raster_over_pixel(d + i * 4, p + i * 4);
                    }
                }
                column += FVM_OVER_BLOCK_PIXELS;
                d += FVM_OVER_BLOCK_PIXELS * 4;
                p += FVM_OVER_BLOCK_PIXELS * 4;
            }
        }
        for (; column < right; ++column, d += 4, p += 4)
        {
            fvm_raster_over_pixel(d, p);
        }
    }
}


/* EN/RU: See raster_blit.h. / См. raster_blit.h. */
void fvm_raster_over_scaled(FVM_RasterSurface *dst, const FVM_RasterSurface *src, int x, int y, int width, int height)
{
    int left = x > 0 ? x : 0;
    int top = y > 0 ? y : 0;
    int right = x + width < (int)dst->width ? x + width : (int)dst->width;
    int bottom = y + height < (int)dst->height ? y + height : (int)dst->height;
    int row, column;
    size_t step_x, step_y, source_y;
    if (left >= right || top >= bottom || width <= 0 || height <= 0 || !src->width || !src->height)
    {
        return;
    }
    step_x = ((size_t)src->width << FVM_BLIT_SCALE_BITS) / (size_t)width;
    step_y = ((size_t)src->height << FVM_BLIT_SCALE_BITS) / (size_t)height;
    source_y = (size_t)(top - y) * step_y;
    for (row = top; row < bottom; ++row, source_y += step_y)
    {
        unsigned char *d = dst->pixels + row * dst->stride + left * 4;
        const unsigned char *p = src->pixels + (source_y >> FVM_BLIT_SCALE_BITS) * src->stride;
        size_t source_x = (size_t)(left - x) * step_x;
        for (column = left; column < right; ++column, d += 4, source_x += step_x)
        {
            fvm_raster_over_pixel(d, p + (source_x >> FVM_BLIT_SCALE_BITS) * 4);
        }
    }
}
