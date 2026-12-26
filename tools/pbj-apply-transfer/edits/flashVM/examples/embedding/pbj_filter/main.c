/* Copyright (c) 2026 bhgv
 * EN: Compute the extended rectangle without allocating a bitmap.
 * RU: Вычислить расширенный прямоугольник без выделения растра.
 */
#include <stdio.h>
#include "flashvm/pbj_filter.h"


int main(void)
{
    const FVM_PbjFilterExtensions extensions = {5, 6, 7, 8};
    FVM_PbjFilterBounds bounds;
    FVM_PbjFilterRegion region;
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
    return 0;
}
