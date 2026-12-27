/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify exact FTE paint metadata, geometry, disposal and scene colors.
 * RU: Проверить точные краски FTE, геометрию, освобождение и цвета сцены.
 */
#ifndef FVM_TEST_AVM2_FTE_PAINT_CHECKS_HPP
#define FVM_TEST_AVM2_FTE_PAINT_CHECKS_HPP
#include "../src/avm2/fte_line_layout.h"
#include "../src/avm2/debug_values.hpp"
#include <cstdio>

namespace avm2_fte_line_test
{


/* EN: Check interior ink for an isolated paint, not merely its logical box.
 * RU: Проверить внутреннюю часть отдельно окрашенного контура, не его рамку. */
inline bool paint_contains(const FVM_FTEPaint &paint, double x, int expected)
{
    int hit = -1;
    return fvm_path_hit_test(paint.path, x, -8, 0, 0, &hit) == FVM_OK && hit == expected;
}


/* [GC:] EN: Read a source held by the movie after GC; both output layouts are
 * independently owned. Check full line and wrapped suffix; dispose twice.
 * RU: Прочитать источник, удерживаемый роликом после GC; обе раскладки независимы.
 * Проверить полную строку и остаток переноса; освободить дважды. */
inline bool mixed_paint(FVM_Context *context, FVM_AVM2Movie *movie, FVM_Object *root)
{
    FVM_Value source;
    FVM_FTELineLayout full = FVM_FTELineLayout();
    FVM_FTELineLayout suffix = FVM_FTELineLayout();
    FVM_FTEPaint red, green, last;
    const bool ok =
        fvm_avm2::debug_declared_field(*root, "paintSource", sizeof("paintSource") - 1, source) == FVM_OK &&
        source.type == FVM_VALUE_OBJECT &&
        fvm_fte_compose_line(context, movie, source.object, 0, 100, 0, &full) == FVM_OK &&
        fvm_fte_line_paint_count(&full) == 2 &&
        fvm_fte_line_paint(&full, 0, &red) == FVM_OK &&
        fvm_fte_line_paint(&full, 1, &green) == FVM_OK &&
        red.color == 0xff0000UL && red.alpha == 1 && green.color == 0x00ff00UL && green.alpha == 0.5 &&
        paint_contains(red, 5, 1) && paint_contains(red, 17, 0) &&
        paint_contains(green, 5, 0) && paint_contains(green, 17, 1) &&
        fvm_fte_line_paint(&full, 2, &green) == FVM_INVALID_ARGUMENT && green.color == 0x00ff00UL &&
        fvm_fte_compose_line(context, movie, source.object, 1, 100, 0, &suffix) == FVM_OK &&
        fvm_fte_line_paint_count(&suffix) == 1 && fvm_fte_line_paint(&suffix, 0, &last) == FVM_OK &&
        last.color == 0x00ff00UL && last.alpha == 0.5 && paint_contains(last, 5, 1);
    fvm_fte_line_layout_dispose(&full);
    fvm_fte_line_layout_dispose(&full);
    fvm_fte_line_layout_dispose(&suffix);
    if (!ok || fvm_fte_line_paint_count(&full) || fvm_fte_line_paint_count(&suffix))
    {
        std::fprintf(stderr, "FTE mixed-paint detached paths failed\n");
        return false;
    }
    return true;
}


/* EN: Read actual RGBA8 scene samples after GC, red opaque and green half alpha.
 * RU: Прочитать реальные RGBA8 пиксели сцены после GC: непрозрачный красный,
 * полупрозрачный зелёный. */
inline bool paint_pixels(const unsigned char *pixels, size_t stride)
{
    const unsigned char *red = pixels + 48 * stride + 15 * 4;
    const unsigned char *green = pixels + 48 * stride + 27 * 4;
    if (red[0] < 240 || red[1] > 4 || red[2] > 4 || red[3] < 240 ||
        green[0] > 4 || green[1] < 240 || green[2] > 4 || green[3] < 120 || green[3] > 136)
    {
        std::fprintf(stderr, "FTE paint pixels failed: red %u %u %u %u green %u %u %u %u\n",
            red[0], red[1], red[2], red[3], green[0], green[1], green[2], green[3]);
        return false;
    }
    return true;
}
}
#endif
