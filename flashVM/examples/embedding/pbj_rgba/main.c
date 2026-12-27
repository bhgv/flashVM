/* Copyright (c) 2026 bhgv
 * EN: Convert packed PBJ RGB and copy a pitched straight RGBA texture.
 * RU: Преобразовать упакованный PBJ RGB и скопировать прямую RGBA-текстуру со шагом.
 */
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_rgba.h"


/* EN: Print packed results and a clipped pitched round trip.
 * RU: Вывести упакованный результат и отсечённое копирование со шагом. */
int main(void)
{
    float rgb[6] = {1.0f, 0.0f, 1.0f, 0.5f, 1.0f, 0.0f};
    unsigned char rgba[8];
    const unsigned char input[12] = {255, 0, 0, 255, 99, 99, 99, 99, 0, 255, 0, 128};
    float texels[8];
    unsigned char target[28];
    FVM_RasterSurface surface;
    FVM_PbjFilterRegion region = {0, 0, 1, 0, 1, 2};
    size_t i;

    if (fvm_pbj_float_rgba8(rgb, 6, 2, 3, 1, rgba, 8) != FVM_OK) {
        return 1;
    }
    for (i = 0; i < 8; i += 4) {
        printf("%u %u %u %u\n", (unsigned int)rgba[i], (unsigned int)rgba[i + 1],
            (unsigned int)rgba[i + 2], (unsigned int)rgba[i + 3]);
    }
    /* EN: Take a normalized texture snapshot without copying row padding.
     * RU: Снять нормированную текстуру без копирования заполнения строк. */
    if (fvm_pbj_rgba8_texture(input, sizeof(input), 1, 2, 8, 4, texels, 8) != FVM_OK) {
        return 2;
    }
    /* EN: Three columns, two rows; two padding bytes after every row.
     * Copy only the middle column; keep the outer pixels and padding.
     * RU: Три столбца, две строки; два байта заполнения после строки.
     * Копировать только средний столбец, сохранить края и заполнение. */
    memset(target, 42, sizeof(target));
    surface.pixels = target;
    surface.width = 3;
    surface.height = 2;
    surface.stride = 14;
    if (fvm_pbj_float_rgba8_region(texels, 8, 1, 2, 4, 1,
        &region, &surface, sizeof(target)) != FVM_OK) {
        return 3;
    }
    for (i = 4; i < sizeof(target); i += surface.stride) {
        printf("%u %u %u %u | %u %u\n", (unsigned int)target[i],
            (unsigned int)target[i + 1], (unsigned int)target[i + 2],
            (unsigned int)target[i + 3], (unsigned int)target[i - 1],
            (unsigned int)target[i + 8]);
    }
    return 0;
}
