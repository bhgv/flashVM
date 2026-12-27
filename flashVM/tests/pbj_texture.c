/* Copyright (c) 2026 bhgv
 * EN: Test nearest, linear, clamped and zero-border float texture samples.
 * RU: Проверить ближайшие, линейные, ограниченные и нулевые отсчёты float-текстуры.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "flashvm/pbj_texture.h"


/* EN: Verify exact test values. / RU: Проверить точные тестовые значения. */
static int check(int ok, const char *label)
{
    if (!ok) {
        fprintf(stderr, "PBJ texture: %s\n", label);
    }
    return ok;
}


/* EN: Exercise counted views without any renderer or VM.
 * RU: Проверить представления с длиной без рендерера и VM. */
int main(void)
{
    float cells[8] = {0, 10, 2, 12, 4, 14, 6, 16};
    float result[2] = {91, 92};
    FVM_PbjTextureView view;
    uint32_t bits;
    float test;
    int ok;

    view.cells = cells;
    view.cell_count = 8;
    view.width = 2;
    view.height = 2;
    view.channels = 2;
    ok = check(fvm_pbj_texture_sample(&view, 0.5f, 0.5f, FVM_PBJ_TEXTURE_NEAREST,
        FVM_PBJ_TEXTURE_CLAMP, result, 2) == FVM_OK &&
        result[0] == 0 && result[1] == 10, "first pixel center");
    ok = check(fvm_pbj_texture_sample(&view, 1, 1, FVM_PBJ_TEXTURE_NEAREST,
        FVM_PBJ_TEXTURE_CLAMP, result, 2) == FVM_OK &&
        result[0] == 6 && result[1] == 16, "nearest tie convention") && ok;
    ok = check(fvm_pbj_texture_sample(&view, 1, 1, FVM_PBJ_TEXTURE_LINEAR,
        FVM_PBJ_TEXTURE_CLAMP, result, 2) == FVM_OK &&
        result[0] == 3 && result[1] == 13, "bilinear center") && ok;
    ok = check(fvm_pbj_texture_sample(&view, -9, 12, FVM_PBJ_TEXTURE_LINEAR,
        FVM_PBJ_TEXTURE_CLAMP, result, 2) == FVM_OK &&
        result[0] == 4 && result[1] == 14, "edge extension") && ok;
    ok = check(fvm_pbj_texture_sample(&view, 2, 0.5f, FVM_PBJ_TEXTURE_LINEAR,
        FVM_PBJ_TEXTURE_ZERO, result, 2) == FVM_OK &&
        result[0] == 0 && result[1] == 0, "outside center zero") && ok;
    ok = check(fvm_pbj_texture_sample(&view, 0.25f, 0.25f, FVM_PBJ_TEXTURE_LINEAR,
        FVM_PBJ_TEXTURE_ZERO, result, 2) == FVM_OK &&
        result[0] == 0 && result[1] == 10, "inside taps clamp") && ok;
    view.cell_count = 7;
    ok = check(fvm_pbj_texture_sample(&view, 1, 1, FVM_PBJ_TEXTURE_LINEAR,
        FVM_PBJ_TEXTURE_CLAMP, result, 2) == FVM_INVALID_ARGUMENT &&
        result[0] == 0 && result[1] == 10, "bad capacity unchanged") && ok;
    view.cell_count = 8;
    ok = check(fvm_pbj_texture_sample(&view, 1, 1, FVM_PBJ_TEXTURE_LINEAR,
        FVM_PBJ_TEXTURE_CLAMP, cells, 2) == FVM_OK &&
        cells[0] == 3 && cells[1] == 13, "overlap snapshot") && ok;
    if (sizeof(test) == sizeof(bits)) {
        bits = 0x3f800000UL;
        memcpy(&test, &bits, sizeof(bits));
        if (test == 1.0f) {
            bits = 0x7fc00000UL;
            memcpy(&cells[7], &bits, sizeof(bits));
            ok = check(fvm_pbj_texture_sample(&view, 1.5f, 1.5f, FVM_PBJ_TEXTURE_LINEAR,
                FVM_PBJ_TEXTURE_CLAMP, result, 2) == FVM_ERROR &&
                result[0] == 0 && result[1] == 10, "nonfinite tap unchanged") && ok;
        }
    }
    if (ok) {
        puts("PBJ texture nearest, linear, borders and rollback passed");
    }
    return ok ? 0 : 1;
}
