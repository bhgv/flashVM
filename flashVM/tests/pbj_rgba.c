/* Copyright (c) 2026 bhgv
 * EN: Test common normalized RGBA conversion, exact capacities and rollback.
 * RU: Проверить общее преобразование RGBA, точные ёмкости и откат.
 */
#include <float.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "flashvm/pbj_rgba.h"


/* EN: Report one failure without aborting. / RU: Сообщить ошибку без abort. */
static int check(int ok, const char *reason)
{
    if (!ok) {
        fprintf(stderr, "PBJ RGBA: %s\n", reason);
    }
    return ok;
}


/* EN: Validate all supported target layouts and fail before first write.
 * RU: Проверить форматы цели и отказ до первой записи.
 */
int main(void)
{
    float rgb[6] = {1.0f, 0.0f, 1.0f, -0.5f, 0.5f, 2.0f};
    float rgba[8] = {0.0f, 1.0f, 0.5f, 0.5f, 0.25f, 0.75f, 1.2f, -1.0f};
    unsigned char out[8];
    const unsigned char expected_rgb[8] = {255, 0, 255, 255, 0, 128, 255, 255};
    const unsigned char expected_rgba[8] = {0, 255, 128, 128, 64, 191, 255, 0};
    const unsigned char opaque[8] = {0, 255, 128, 255, 64, 191, 255, 255};
    int ok;
    uint32_t bits;
    float test;

    ok = check(fvm_pbj_float_rgba8(rgb, 6, 2, 3, 1, out, 8) == FVM_OK &&
               memcmp(out, expected_rgb, 8) == 0, "RGB with alpha 255");
    ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 4, 1, out, 8) == FVM_OK &&
               memcmp(out, expected_rgba, 8) == 0, "RGBA and clipping") && ok;
    ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 4, 0, out, 8) == FVM_OK &&
               memcmp(out, opaque, 8) == 0, "opaque target") && ok;
    ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 2, 1, out, 8) == FVM_INVALID_ARGUMENT &&
               memcmp(out, opaque, 8) == 0, "unsupported arity") && ok;
    ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 4, 1, out, 7) == FVM_INVALID_ARGUMENT &&
               memcmp(out, opaque, 8) == 0, "invalid capacity") && ok;
    ok = check(fvm_pbj_float_rgba8(rgba, 8, (size_t)-1, 4, 1, out, 8) ==
               FVM_INVALID_ARGUMENT && memcmp(out, opaque, 8) == 0,
               "overflow rejected") && ok;
    /* EN: Exercise nonfinite rejection on IEEE binary32 hosts.
     * RU: Проверить отказ неконечных значений на хостах IEEE binary32. */
    if (sizeof(test) == sizeof(bits)) {
        bits = 0x3f800000UL;
        memcpy(&test, &bits, sizeof(bits));
        if (test == 1.0f) {
            bits = 0x7fc00000UL;
            memcpy(&rgba[7], &bits, sizeof(bits));
            ok = check(fvm_pbj_float_rgba8(rgba, 8, 2, 4, 0, out, 8) ==
                       FVM_INVALID_ARGUMENT && memcmp(out, opaque, 8) == 0,
                       "nonfinite ignored alpha rejected before write") && ok;
        }
    }
    if (ok) {
        puts("PBJ RGBA8 finite conversion and rollback passed");
    }
    return ok ? 0 : 1;
}
