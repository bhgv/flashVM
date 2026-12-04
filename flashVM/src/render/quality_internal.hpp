/* FlashVM: explicit antialias policy for context-owned MovieClip rendering.
 * Public standalone path APIs retain their existing antialiased behavior. */
#ifndef FVM_RENDER_QUALITY_INTERNAL_HPP
#define FVM_RENDER_QUALITY_INTERNAL_HPP /* Private rendering-quality interfaces. */
#include "flashvm/bitmap_paint.h"
#include "flashvm/gradient.h"
#include "flashvm/path.h"
#include "stroke_caps.hpp"
#include <cmath>


/* EN: Bound stroke extensions along either axis in half stroke widths.
 * RU: Ограничить выступ обводки по каждой оси в половинах её толщины. */
inline double fvm_stroke_extent_factor(FVM_StrokeCaps cap, unsigned join, double miter_limit)
{
    /* EN: A clipped tip can reach one half width across the angle bisector.
     * RU: Срез угла может выступать на половину толщины поперёк биссектрисы. */
    return join == FVM_STROKE_JOIN_MITER ? std::sqrt(miter_limit * miter_limit + 1.0) :
        (cap.start == FVM_STROKE_CAP_SQUARE || cap.end == FVM_STROKE_CAP_SQUARE) ? FVM_STROKE_SQUARE_BOUND_FACTOR : 1.0;
}


/* Analytic round/round curves, straight strokes and certified linear Beziers.
 * Other selected curves return UNSUPPORTED without changing either output. */
FVM_Result fvm_path_stroke_bounds_style(
    const FVM_Path *, double width, FVM_StrokeCaps cap, unsigned join, FVM_PathBounds *, int *has_segments,
    double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT);


/* Test geometry with selected caps/joins, independently of raster availability or quality. */
FVM_Result fvm_path_hit_test_style(
    const FVM_Path *, double x, double y, double width, int even_odd, int *out, FVM_StrokeCaps cap, unsigned join,
    double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT);


/* Render vector coverage with per-call AA; no process/global renderer state is changed. */
FVM_Result fvm_path_draw_quality(const FVM_Path *,
                                 FVM_RasterSurface *,
                                 FVM_RasterColor,
                                 double width,
                                 int even_odd,
                                 bool antialias,
                                 FVM_StrokeCaps cap = FVM_STROKE_CAP_ROUND,
                                 unsigned join = FVM_STROKE_JOIN_ROUND,
                                 double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT);
/* Composite a source image through a path mask with the selected coverage policy. */
FVM_Result
fvm_path_mask_quality(const FVM_Path *, FVM_RasterSurface *, const FVM_RasterSurface *, int even_odd, bool antialias);


/* Sample the existing gradient, then use the selected vector-edge coverage policy. */
FVM_Result fvm_path_draw_gradient_quality(
    const FVM_Path *, FVM_RasterSurface *, const FVM_Gradient *, int even_odd, bool antialias);


/* Select the spread mode and per-call edge coverage without changing global raster state. */
FVM_Result fvm_path_draw_gradient_spread_quality(
    const FVM_Path *, FVM_RasterSurface *, const FVM_Gradient *, int even_odd, unsigned int spread, bool antialias);


/* Stroke-gradient sampling uses a positive destination-space width and local edge policy. */
FVM_Result fvm_path_stroke_gradient_quality(
    const FVM_Path *, FVM_RasterSurface *, const FVM_Gradient *, double width, unsigned int spread, bool antialias);


/* Shared explicit color policy; width zero fills, positive destination width strokes. */
FVM_Result fvm_path_gradient_paint_quality(const FVM_Path *,
                                           FVM_RasterSurface *,
                                           const FVM_Gradient *,
                                           double width,
                                           int even_odd,
                                           unsigned int spread,
                                           unsigned int interpolation,
                                           bool antialias);


/* Explicit interior radial focal sampling; focal zero retains the legacy center path. */
FVM_Result fvm_path_gradient_focal_quality(const FVM_Path *,
                                           FVM_RasterSurface *,
                                           const FVM_Gradient *,
                                           double width,
                                           int even_odd,
                                           unsigned int spread,
                                           unsigned int interpolation,
                                           double focal,
                                           bool antialias,
                                           FVM_StrokeCaps cap = FVM_STROKE_CAP_ROUND,
                                           unsigned join = FVM_STROKE_JOIN_ROUND,
                                           double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT);


/* A zero width selects fill coverage; a positive width selects backend stroke coverage. */
FVM_Result fvm_path_mask_width_quality(const FVM_Path *,
                                       FVM_RasterSurface *,
                                       const FVM_RasterSurface *,
                                       double width,
                                       int even_odd,
                                       bool antialias,
                                       FVM_StrokeCaps cap = FVM_STROKE_CAP_ROUND,
                                       unsigned join = FVM_STROKE_JOIN_ROUND,
                                       double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT);


/* Sample existing bitmap paint without changing its smoothing option; select only edge AA. */
FVM_Result fvm_path_draw_bitmap_quality(
    const FVM_Path *, FVM_RasterSurface *, const FVM_BitmapPaint *, int even_odd, bool antialias);
/* Destination-space limit shared by bitmap stroke validation and its coverage preparation. */
#define FVM_BITMAP_STROKE_MAX_WIDTH 4096.0


/* Width zero fills; positive width applies the selected stroke mask to sampled pixels. */
FVM_Result fvm_path_bitmap_paint_quality(const FVM_Path *,
                                         FVM_RasterSurface *,
                                         const FVM_BitmapPaint *,
                                         double width,
                                         int even_odd,
                                         bool antialias,
                                         FVM_StrokeCaps cap = FVM_STROKE_CAP_ROUND,
                                         unsigned join = FVM_STROKE_JOIN_ROUND,
                                         double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT);
#endif
