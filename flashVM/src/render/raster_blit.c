/* Copyright (c) 2026 bhgv
 * EN: Native pixel compositor for frozen FlashVM render layers.
 * RU: Нативная композиция пикселей замороженных слоёв FlashVM.
 */
#include "raster_blit.h"
#include <string.h>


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
        for (column = left; column < right; ++column, d += 4, p += 4)
        {
            unsigned alpha = p[3];
            if (alpha == 255)
            {
                memcpy(d, p, 4);
            }
            else if (alpha)
            {
                unsigned base = d[3] * (255 - alpha);
                unsigned total = alpha * 255 + base;
                unsigned channel;
                for (channel = 0; channel < 3; ++channel)
                {
                    d[channel] = (unsigned char)((p[channel] * alpha * 255 + d[channel] * base + total / 2) / total);
                }
                d[3] = (unsigned char)((total + 127) / 255);
            }
        }
    }
}
