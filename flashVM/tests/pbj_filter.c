/* Copyright (c) 2026 bhgv
 * EN: Verify signed ShaderFilter extent geometry and invalid-input rollback.
 * RU: Проверить геометрию знаковых расширений ShaderFilter и откат при ошибках.
 */
#include <stdio.h>
#include "flashvm/pbj_filter.h"


/* EN: Report failed case without aborting. / RU: Сообщить ошибку без abort. */
static int check(int ok, const char *label)
{
    if (!ok) {
        fprintf(stderr, "PBJ filter bounds: %s\n", label);
    }
    return ok;
}


/* EN: Check complete bitmap bounds and signed extremes.
 * RU: Проверить границы целого растра и знаковые крайние значения. */
int main(void)
{
    FVM_PbjFilterExtensions ext = {0, 0, 0, 0};
    FVM_PbjFilterBounds bounds;
    FVM_PbjFilterRegion region;
    int ok;

    ok = check(fvm_pbj_filter_bounds(100, 80, &ext, &bounds) == FVM_OK &&
        bounds.x == 0 && bounds.y == 0 && bounds.width == 100 && bounds.height == 80,
        "zero extensions");
    ext.left = 5;
    ext.top = 6;
    ext.right = 7;
    ext.bottom = 8;
    ok = check(fvm_pbj_filter_bounds(100, 80, &ext, &bounds) == FVM_OK &&
        bounds.x == -5 && bounds.y == -6 && bounds.width == 112 && bounds.height == 94,
        "positive extensions") && ok;
    ext.left = -4;
    ext.top = -10;
    ext.right = -3;
    ext.bottom = -80;
    ok = check(fvm_pbj_filter_bounds(100, 80, &ext, &bounds) == FVM_OK &&
        bounds.x == 4 && bounds.y == 10 && bounds.width == 93 && bounds.height == -10,
        "signed extensions") && ok;
    ext.left = INT32_MIN;
    ext.right = INT32_MAX;
    ok = check(fvm_pbj_filter_bounds(100, 80, &ext, &bounds) == FVM_OK &&
        bounds.x == 2147483648.0 && bounds.width == 99,
        "extreme finite arithmetic") && ok;
    ok = check(fvm_pbj_filter_bounds(0, 80, &ext, &bounds) == FVM_INVALID_ARGUMENT &&
        bounds.x == 2147483648.0 && bounds.width == 99,
        "invalid size unchanged") && ok;
    ok = check(fvm_pbj_filter_region(10, 8, 8, 6, -2, 1, &region) == FVM_OK &&
        region.source_x == 2 && region.source_y == 0 && region.dest_x == 0 &&
        region.dest_y == 1 && region.width == 8 && region.height == 5,
        "negative translation and clipping") && ok;
    ok = check(fvm_pbj_filter_region(10, 8, 8, 6, 6, -4, &region) == FVM_OK &&
        region.source_x == 0 && region.source_y == 4 && region.dest_x == 6 &&
        region.dest_y == 0 && region.width == 2 && region.height == 4,
        "positive translation and clipping") && ok;
    ok = check(fvm_pbj_filter_region(10, 8, 8, 6, INT32_MIN, INT32_MAX, &region) == FVM_OK &&
        region.width == 0 && region.height == 0 && region.source_x == 0,
        "empty extreme translation") && ok;
    ok = check(fvm_pbj_filter_region(UINT32_MAX, 8, UINT32_MAX, 8, INT32_MIN, 0, &region) == FVM_OK &&
        region.source_x == 2147483648UL && region.width == 2147483647UL && region.height == 8,
        "wide unsigned geometry") && ok;
    ok = check(fvm_pbj_filter_region(0, 8, 8, 6, 0, 0, &region) == FVM_INVALID_ARGUMENT &&
        region.width == 2147483647UL, "invalid dimensions unchanged") && ok;
    if (ok) {
        puts("PBJ filter bounds signed and transactional geometry passed");
    }
    return ok ? 0 : 1;
}
