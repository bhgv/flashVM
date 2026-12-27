/* Copyright (c) 2026 bhgv
 * EN: Work rectangles and private pixel functions for display filters.
 * RU: Прямоугольники и внутренние операции растровых фильтров.
 */
#ifndef FVM_RENDER_FILTER_PIXELS_HPP
#define FVM_RENDER_FILTER_PIXELS_HPP /* Guard filter work helpers. */
#include "display_effects.hpp"


/* EN: Half-open rectangle inside an isolated raster.
 * RU: Полуоткрытая область внутри изолированного растра. */
struct FVM_FilterRect
{
    unsigned left;   /* First included column. */
    unsigned top;    /* First included row. */
    unsigned right;  /* First excluded column. */
    unsigned bottom; /* First excluded row. */
};


/* EN: Find the smallest rectangle covering pixels with nonzero alpha.
 * RU: Найти наименьший прямоугольник пикселей с ненулевой альфой. */
FVM_FilterRect fvm_filter_bounds(const FVM_RasterSurface &surface);


/* EN: Expand a rectangle by filter radii, bounded by the layer dimensions.
 * RU: Расширить область на радиусы фильтра в пределах слоя. */
FVM_FilterRect fvm_filter_expand(FVM_FilterRect bounds, const FVM_RasterSurface &surface,
    unsigned horizontal, unsigned vertical);


/* EN: Apply a blur or a colored coverage effect and respect the caller's scratch budget.
 * RU: Применить размытие или цветной эффект покрытия с заданным лимитом памяти. */
FVM_Result fvm_display_shade(FVM_RasterSurface &surface, const FVM_DisplayFilter &filter, size_t available);


/* EN: Report the blur reach and signed light displacement of one shade filter in layer pixels.
 * RU: Вернуть радиусы размытия и знаковое смещение света в пикселях слоя. */
void fvm_display_shade_extent(const FVM_DisplayFilter &filter, unsigned &radius_x, unsigned &radius_y,
    double &dx, double &dy);


/* EN: Apply a single clamped affine matrix or convolution within source coverage bounds.
 * RU: Применить матрицу или свёртку в границах покрытия источника. */
FVM_Result fvm_display_adjust(FVM_RasterSurface &surface, const FVM_DisplayFilter &filter, size_t available);


/* EN: Apply a detached displacement map inside the display layer under the scratch limit.
 * RU: Применить независимую карту смещения внутри слоя с учётом лимита памяти. */
FVM_Result fvm_display_displace(FVM_RasterSurface &surface, const FVM_DisplayFilter &filter, size_t available,
    const FVM_PathBounds *geometry);


/* EN: Execute a detached PBJ layer filter into a staged raster with optional sample poll.
 * RU: Исполнить независимый PBJ-фильтр слоя в частный растр с необязательным опросом. */
FVM_Result fvm_display_shader(FVM_RasterSurface &surface, const FVM_DisplayFilter &filter, size_t available,
    FVM_RasterShaderPoll *poll = 0);


/* EN: Clamp one finite arithmetic component to a straight byte.
 * RU: Ограничить конечное значение компонента диапазоном байта. */
inline unsigned char fvm_filter_byte(double value)
{
    return value <= 0 ? 0 : value >= 255 ? 255 : (unsigned char)(value + 0.5);
}
#endif
