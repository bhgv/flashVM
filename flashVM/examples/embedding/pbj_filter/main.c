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
    if (fvm_pbj_filter_bounds(100, 80, &extensions, &bounds) != FVM_OK) {
        return 1;
    }
    printf("%.0f %.0f %.0f %.0f\n", bounds.x, bounds.y, bounds.width, bounds.height);
    return 0;
}
