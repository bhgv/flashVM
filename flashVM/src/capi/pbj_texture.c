/* Copyright (c) 2026 bhgv
 * EN: Sample finite float pixels with explicit filter and border policy.
 * RU: Выборка конечных float-пикселей с явной фильтрацией и правилом границ.
 */
#include <float.h>
#include <math.h>
#include "pbj_texture_private.h"


/* EN: Check counts before pointer arithmetic.
 * RU: Проверить количества перед арифметикой указателей. */
int pbj_texture_shape(const FVM_PbjTextureView *view, size_t count)
{
    size_t samples;

    if (view == NULL || view->cells == NULL ||
        view->width == 0 || view->height == 0 ||
        view->width > FVM_PBJ_TEXTURE_MAX_EXTENT ||
        view->height > FVM_PBJ_TEXTURE_MAX_EXTENT ||
        view->channels < 1 || view->channels > 4 ||
        view->channels != count ||
        view->width > (size_t)-1 / view->height) {
        return 0;
    }
    samples = view->width * view->height;
    if (samples > (size_t)-1 / view->channels ||
        view->cell_count != samples * view->channels ||
        view->cell_count > (size_t)-1 / sizeof(float)) {
        return 0;
    }
    return 1;
}


/* EN: Clamp an integral coordinate before the size_t conversion.
 * RU: Ограничить целочисленную координату до преобразования size_t. */
static size_t texture_index(double position, size_t extent)
{
    if (position <= 0.0) {
        return 0;
    }
    if (position >= (double)(extent - 1)) {
        return extent - 1;
    }
    return (size_t)position;
}


/* EN: Read weighted finite taps; a zero-weight neighbor is not accessed.
 * RU: Прочитать взвешенные конечные отсчёты; сосед с нулевым весом не читается. */
static int texture_tap(const FVM_PbjTextureView *view, double x, double y,
                       double weight, double *sum)
{
    const float *pixel;
    size_t i;
    size_t row;
    size_t column;

    if (weight == 0.0) {
        return 1;
    }
    column = texture_index(x, view->width);
    row = texture_index(y, view->height);
    pixel = view->cells + (row * view->width + column) * view->channels;
    for (i = 0; i < view->channels; ++i) {
        if (!(pixel[i] >= -FLT_MAX && pixel[i] <= FLT_MAX)) {
            return 0;
        }
        sum[i] += (double)pixel[i] * weight;
    }
    return 1;
}


/* EN/RU: See pbj_texture.h. / См. pbj_texture.h. */
FVM_Result fvm_pbj_texture_sample(const FVM_PbjTextureView *view,
    float x, float y, FVM_PbjTextureFilter filter, FVM_PbjTextureBorder border,
    float *result, size_t result_count)
{
    double sum[4];
    double left;
    double top;
    double frac_x;
    double frac_y;
    size_t i;

    if (!pbj_texture_shape(view, result_count) || result == NULL ||
        !(x >= -FLT_MAX && x <= FLT_MAX && y >= -FLT_MAX && y <= FLT_MAX) ||
        (filter != FVM_PBJ_TEXTURE_NEAREST && filter != FVM_PBJ_TEXTURE_LINEAR) ||
        (border != FVM_PBJ_TEXTURE_CLAMP && border != FVM_PBJ_TEXTURE_ZERO)) {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < result_count; ++i) {
        sum[i] = 0.0;
    }
    if (border == FVM_PBJ_TEXTURE_ZERO &&
        (x < 0.0 || x >= (double)view->width || y < 0.0 || y >= (double)view->height)) {
        /* EN: A center outside the image has no contributing taps.
         * RU: У центра вне изображения нет участвующих отсчётов. */
    } else if (filter == FVM_PBJ_TEXTURE_NEAREST) {
        if (!texture_tap(view, floor((double)x), floor((double)y), 1.0, sum)) {
            return FVM_ERROR;
        }
    } else {
        left = floor((double)x - 0.5);
        top = floor((double)y - 0.5);
        frac_x = (double)x - 0.5 - left;
        frac_y = (double)y - 0.5 - top;
        if (!texture_tap(view, left, top, (1.0 - frac_x) * (1.0 - frac_y), sum) ||
            !texture_tap(view, left + 1.0, top, frac_x * (1.0 - frac_y), sum) ||
            !texture_tap(view, left, top + 1.0, (1.0 - frac_x) * frac_y, sum) ||
            !texture_tap(view, left + 1.0, top + 1.0, frac_x * frac_y, sum)) {
            return FVM_ERROR;
        }
    }
    for (i = 0; i < result_count; ++i) {
        if (!(sum[i] >= -FLT_MAX && sum[i] <= FLT_MAX)) {
            return FVM_ERROR;
        }
    }
    for (i = 0; i < result_count; ++i) {
        result[i] = (float)sum[i];
    }
    return FVM_OK;
}
