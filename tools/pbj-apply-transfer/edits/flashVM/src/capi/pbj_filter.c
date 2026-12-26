/* Copyright (c) 2026 bhgv
 * EN: Shared arithmetic of finite ShaderFilter extensions.
 * RU: Общая арифметика конечных расширений ShaderFilter.
 */
#include "flashvm/pbj_filter.h"


/* EN/RU: See pbj_filter.h. / См. pbj_filter.h. */
FVM_Result fvm_pbj_filter_bounds(uint32_t width, uint32_t height,
    const FVM_PbjFilterExtensions *extensions, FVM_PbjFilterBounds *out)
{
    FVM_PbjFilterBounds value;

    if (extensions == NULL || out == NULL || width == 0 || height == 0) {
        return FVM_INVALID_ARGUMENT;
    }
    value.x = -(double)extensions->left;
    value.y = -(double)extensions->top;
    value.width = (double)width + extensions->left + extensions->right;
    value.height = (double)height + extensions->top + extensions->bottom;
    *out = value;
    return FVM_OK;
}


/* EN/RU: See pbj_filter.h. / См. pbj_filter.h. */
FVM_Result fvm_pbj_filter_region(uint32_t source_width, uint32_t source_height,
    uint32_t dest_width, uint32_t dest_height, int32_t x, int32_t y, FVM_PbjFilterRegion *out)
{
    FVM_PbjFilterRegion value = {0, 0, 0, 0, 0, 0};
    double left, top, right, bottom;

    if (!source_width || !source_height || !dest_width || !dest_height || !out) {
        return FVM_INVALID_ARGUMENT;
    }
    left = x > 0 ? (double)x : 0.0;
    top = y > 0 ? (double)y : 0.0;
    right = (double)x + source_width;
    bottom = (double)y + source_height;
    if (right > dest_width) {
        right = dest_width;
    }
    if (bottom > dest_height) {
        bottom = dest_height;
    }
    if (right > left && bottom > top) {
        value.source_x = (uint32_t)(left - x);
        value.source_y = (uint32_t)(top - y);
        value.dest_x = (uint32_t)left;
        value.dest_y = (uint32_t)top;
        value.width = (uint32_t)(right - left);
        value.height = (uint32_t)(bottom - top);
    }
    *out = value;
    return FVM_OK;
}
