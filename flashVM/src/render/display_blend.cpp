/* Copyright (c) 2026 bhgv
 * EN: Composite a Flash display layer in straight RGBA with explicit coverage.
 * RU: Композиция слоя Flash в RGBA с явным учётом покрытия.
 */
#include "display_effects.hpp"
#include "raster_blit.h"
#include <cstring>

namespace
{


/* EN: Return the authored blend component at complete source and destination coverage.
 * RU: Вычислить компонент смешивания при полном покрытии источника и фона. */
unsigned component(unsigned front, unsigned back, unsigned mode)
{
    switch (mode)
    {
        case FVM_BLEND_MULTIPLY:
            return (front * back + 127U) / 255U;
        case FVM_BLEND_SCREEN:
            return 255U - ((255U - front) * (255U - back) + 127U) / 255U;
        case FVM_BLEND_LIGHTEN:
            return front > back ? front : back;
        case FVM_BLEND_DARKEN:
            return front < back ? front : back;
        case FVM_BLEND_DIFFERENCE:
            return front > back ? front - back : back - front;
        case FVM_BLEND_ADD:
            return front + back > 255U ? 255U : front + back;
        case FVM_BLEND_SUBTRACT:
            return back > front ? back - front : 0;
        case FVM_BLEND_INVERT:
            return 255U - back;
        case FVM_BLEND_OVERLAY:
        case FVM_BLEND_HARDLIGHT:
            if ((mode == FVM_BLEND_OVERLAY ? back : front) < 128U)
            {
                return (2U * front * back + 127U) / 255U;
            }
            return 255U - (2U * (255U - front) * (255U - back) + 127U) / 255U;
    }
    return front;
}


/* EN: Modulate alpha for a mask operand inside an isolated parent layer.
 * RU: Изменить альфу маской внутри изолированного родительского слоя. */
void modulate(FVM_RasterSurface &destination, const FVM_RasterSurface &source, bool erase)
{
    for (unsigned y = 0; y < destination.height; ++y)
    {
        unsigned char *back = destination.pixels + y * destination.stride;
        const unsigned char *front = source.pixels + y * source.stride;
        for (unsigned x = 0; x < destination.width; ++x, back += 4, front += 4)
        {
            unsigned mask = erase ? 255U - front[3] : front[3];
            back[3] = (unsigned char)((back[3] * mask + 127U) / 255U);
            if (!back[3])
            {
                std::memset(back, 0, 4);
            }
        }
    }
}
}


/* EN/RU: See display_effects.hpp. / См. display_effects.hpp. */
void fvm_display_blend(FVM_RasterSurface &destination, const FVM_RasterSurface &source, unsigned mode, bool in_layer)
{
    if (mode <= FVM_BLEND_LAYER)
    {
        fvm_raster_over(&destination, &source, 0, 0);
        return;
    }
    if (mode == FVM_BLEND_ALPHA || mode == FVM_BLEND_ERASE)
    {
        if (in_layer)
        {
            modulate(destination, source, mode == FVM_BLEND_ERASE);
        }
        return;
    }
    for (unsigned y = 0; y < destination.height; ++y)
    {
        unsigned char *back = destination.pixels + y * destination.stride;
        const unsigned char *front = source.pixels + y * source.stride;
        for (unsigned x = 0; x < destination.width; ++x, back += 4, front += 4)
        {
            if (!front[3])
            {
                continue;
            }

            /* Coverage is split into source-only, overlap and destination-only parts. */
            unsigned overlap = front[3] * back[3];
            unsigned visible_source = front[3] * (255U - back[3]);
            unsigned visible_dest = back[3] * (255U - front[3]);
            unsigned opacity = overlap + visible_source + visible_dest;
            for (unsigned channel = 0; channel < 3; ++channel)
            {
                unsigned mixed = component(front[channel], back[channel], mode);
                back[channel] = (unsigned char)((front[channel] * visible_source + mixed * overlap +
                    back[channel] * visible_dest + opacity / 2U) / opacity);
            }
            back[3] = (unsigned char)((opacity + 127U) / 255U);
        }
    }
}
