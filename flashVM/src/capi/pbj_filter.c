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


/* EN: Intersect integer source extents translated by exact double offsets,
 * which may exceed signed32 after an extension. Inputs already validated.
 * Returns a by-value clipped window; no memory except local arithmetic.
 * RU: Пересечь целые размеры источника при точном сдвиге double, который
 * после расширения может выйти за signed32. Входы уже проверены.
 * Возвращает отсечённое окно по значению; только локальная арифметика.
 */
static FVM_PbjFilterRegion clip_region(uint32_t source_width, uint32_t source_height,
    uint32_t dest_width, uint32_t dest_height, double x, double y)
{
    FVM_PbjFilterRegion value = {0, 0, 0, 0, 0, 0};
    double left, top, right, bottom;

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
    return value;
}


/* EN/RU: See pbj_filter.h. / См. pbj_filter.h. */
FVM_Result fvm_pbj_filter_region(uint32_t source_width, uint32_t source_height,
    uint32_t dest_width, uint32_t dest_height, int32_t x, int32_t y, FVM_PbjFilterRegion *out)
{
    if (!source_width || !source_height || !dest_width || !dest_height || !out) {
        return FVM_INVALID_ARGUMENT;
    }
    *out = clip_region(source_width, source_height, dest_width, dest_height, x, y);
    return FVM_OK;
}


/* EN/RU: See pbj_filter.h. / См. pbj_filter.h. */
FVM_Result fvm_pbj_filter_extended_grid(uint32_t source_width, uint32_t source_height,
    const FVM_PbjFilterExtensions *extensions, uint32_t dest_width, uint32_t dest_height,
    int32_t x, int32_t y, FVM_PbjFilterGrid *out)
{
    FVM_PbjFilterBounds bounds;
    FVM_PbjFilterGrid value = {0, 0, 0, 0, {0, 0, 0, 0, 0, 0}};
    FVM_Result status;

    if (!dest_width || !dest_height || !out) {
        return FVM_INVALID_ARGUMENT;
    }
    status = fvm_pbj_filter_bounds(source_width, source_height, extensions, &bounds);
    if (status != FVM_OK) {
        return status;
    }
    value.origin_x = bounds.x + 0.5;
    value.origin_y = bounds.y + 0.5;
    if (bounds.width > 0 && bounds.height > 0) {
        if (bounds.width > UINT32_MAX || bounds.height > UINT32_MAX) {
            return FVM_OUT_OF_MEMORY;
        }
        value.width = (uint32_t)bounds.width;
        value.height = (uint32_t)bounds.height;
        value.clip = clip_region(value.width, value.height, dest_width, dest_height,
            (double)x + bounds.x, (double)y + bounds.y);
    }
    *out = value;
    return FVM_OK;
}
