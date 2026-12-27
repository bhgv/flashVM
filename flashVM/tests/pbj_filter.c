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
    FVM_PbjFilterGrid grid;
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
    ext.left = 1;
    ext.top = 2;
    ext.right = 3;
    ext.bottom = 4;
    ok = check(fvm_pbj_filter_extended_grid(4, 3, &ext, 10, 10, 0, 1, &grid) == FVM_OK &&
        grid.origin_x == -0.5 && grid.origin_y == -1.5 && grid.width == 8 &&
        grid.height == 9 && grid.clip.source_x == 1 && grid.clip.source_y == 1 &&
        grid.clip.dest_x == 0 && grid.clip.dest_y == 0 &&
        grid.clip.width == 7 && grid.clip.height == 8,
        "asymmetric expansion clipped at left and top") && ok;
    ok = check(fvm_pbj_filter_extended_grid(4, 3, &ext, 5, 6, 4, 5, &grid) == FVM_OK &&
        grid.clip.source_x == 0 && grid.clip.source_y == 0 &&
        grid.clip.dest_x == 3 && grid.clip.dest_y == 3 &&
        grid.clip.width == 2 && grid.clip.height == 3,
        "asymmetric expansion clipped at right and bottom") && ok;
    ext.left = -1;
    ext.top = -2;
    ext.right = 1;
    ext.bottom = 0;
    ok = check(fvm_pbj_filter_extended_grid(4, 3, &ext, 10, 10, 1, 1, &grid) == FVM_OK &&
        grid.origin_x == 1.5 && grid.origin_y == 2.5 && grid.width == 4 &&
        grid.height == 1 && grid.clip.dest_x == 2 && grid.clip.dest_y == 3 &&
        grid.clip.width == 4 && grid.clip.height == 1,
        "signed crop retains original coordinate origin") && ok;
    ext.top = -3;
    ok = check(fvm_pbj_filter_extended_grid(4, 3, &ext, 10, 10, 1, 1, &grid) == FVM_OK &&
        grid.origin_y == 3.5 && grid.width == 0 && grid.height == 0 &&
        grid.clip.width == 0 && grid.clip.height == 0,
        "empty crop") && ok;
    ext.left = INT32_MAX;
    ext.right = INT32_MAX;
    ext.top = 0;
    ok = check(fvm_pbj_filter_extended_grid(2, 1, &ext, 4, 4, 0, 0, &grid) == FVM_OUT_OF_MEMORY &&
        grid.origin_y == 3.5 && grid.width == 0, "unrepresentable width preserves output") && ok;
    ext.right = 0;
    ok = check(fvm_pbj_filter_extended_grid(2, 1, &ext, 4, 4, INT32_MIN, 0, &grid) == FVM_OK &&
        grid.width == 2147483649UL && grid.clip.width == 0 &&
        grid.origin_x == -2147483646.5,
        "translation below INT32_MIN does not wrap") && ok;
    ext.left = INT32_MIN;
    ext.right = INT32_MAX;
    ok = check(fvm_pbj_filter_extended_grid(5, 1, &ext, 4, 4, INT32_MAX, 0, &grid) == FVM_OK &&
        grid.width == 4 && grid.clip.width == 0 && grid.origin_x == 2147483648.5,
        "translation above INT32_MAX does not wrap") && ok;
    ok = check(fvm_pbj_filter_extended_grid(5, 1, NULL, 4, 4, 0, 0, &grid) == FVM_INVALID_ARGUMENT &&
        grid.origin_x == 2147483648.5 && grid.width == 4, "invalid extended grid unchanged") && ok;
    if (ok) {
        puts("PBJ filter bounds, extended grid, signed and transactional geometry passed");
    }
    return ok ? 0 : 1;
}
