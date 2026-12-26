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
