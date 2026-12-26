/* Copyright (c) 2026 bhgv
 * EN: Convert two finite PBJ RGB result samples for a native image target.
 * RU: Преобразовать два конечных RGB-отсчёта PBJ для нативного растра.
 */
#include <stdio.h>
#include "flashvm/pbj_rgba.h"


/* EN: Print two packed RGBA8 pixels. / RU: Вывести два упакованных пикселя RGBA8. */
int main(void)
{
    float rgb[6] = {1.0f, 0.0f, 1.0f, 0.5f, 1.0f, 0.0f};
    unsigned char rgba[8];
    size_t i;

    if (fvm_pbj_float_rgba8(rgb, 6, 2, 3, 1, rgba, 8) != FVM_OK) {
        return 1;
    }
    for (i = 0; i < 8; i += 4) {
        printf("%u %u %u %u\n", (unsigned int)rgba[i], (unsigned int)rgba[i + 1],
            (unsigned int)rgba[i + 2], (unsigned int)rgba[i + 3]);
    }
    return 0;
}
