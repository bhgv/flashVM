/* Copyright (c) 2026 bhgv
 * EN: Compute the extended rectangle without allocating a bitmap.
 * RU: Вычислить расширенный прямоугольник без выделения растра.
 */
#include <stdio.h>
#include "flashvm/pbj_filter.h"


/* EN: Show extent, ordinary clipping and extended grid using stack values.
 * No arguments, no allocated resources. Return 1 when any C API fails.
 * RU: Показать размеры, обычное отсечение и расширенную сетку на стеке.
 * Без аргументов и выделенных ресурсов. Вернуть 1 при отказе C API.
 */
int main(void)
{
    const FVM_PbjFilterExtensions extensions = {5, 6, 7, 8};
    FVM_PbjFilterBounds bounds;
    FVM_PbjFilterRegion region;
    FVM_PbjFilterGrid grid;
    if (fvm_pbj_filter_bounds(100, 80, &extensions, &bounds) != FVM_OK) {
        return 1;
    }
    printf("%.0f %.0f %.0f %.0f\n", bounds.x, bounds.y, bounds.width, bounds.height);
    if (fvm_pbj_filter_region(10, 8, 8, 6, -2, 1, &region) != FVM_OK) {
        return 1;
    }
    printf("%lu %lu %lu %lu %lu %lu\n", (unsigned long)region.source_x, (unsigned long)region.source_y,
        (unsigned long)region.dest_x, (unsigned long)region.dest_y,
        (unsigned long)region.width, (unsigned long)region.height);
    /* EN: The original bitmap origin lands at (2,1); the extension begins
     * outside the target. Clip does not change the full-grid sample centers.
     * RU: Исходный растр начинается в (2,1); расширение выходит за цель.
     * Отсечение не меняет центры отсчётов полной сетки. */
    if (fvm_pbj_filter_extended_grid(10, 8, &extensions, 8, 6, 2, 1, &grid) != FVM_OK) {
        return 1;
    }
    printf("%.1f %.1f %lu %lu | %lu %lu %lu %lu %lu %lu\n",
        grid.origin_x, grid.origin_y, (unsigned long)grid.width, (unsigned long)grid.height,
        (unsigned long)grid.clip.source_x, (unsigned long)grid.clip.source_y,
        (unsigned long)grid.clip.dest_x, (unsigned long)grid.clip.dest_y,
        (unsigned long)grid.clip.width, (unsigned long)grid.clip.height);
    return 0;
}
