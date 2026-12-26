/* FlashVM: managed gradient-paint decoding for MovieClip vector rendering. */
#ifndef FVM_STANDARD_GRADIENT_HPP
#define FVM_STANDARD_GRADIENT_HPP /* Include guard for gradient graph rendering. */
#include "../core/runtime.hpp"
#include "../render/stroke_caps.hpp"
#include "../render/movie_raster.h"
#include "flashvm/gradient.h"
#include "flashvm/projective_paint.h"


/* EN: Validated gradient values before their copy to a clip's private state.
 * RU: Проверенные параметры градиента до копирования в состояние клипа. */
struct FVM_ClipGradient
{
    FVM_Affine matrix;         /* Maps unnormalized script gradient coordinates to local pixels. */
    FVM_GradientType type;     /* Linear or radial geometry. */
    FVM_GradientSpread spread; /* Behavior outside the endpoints. */
    unsigned int interpolation; /* Encoded RGB or linear-light RGB. */
    double focal;              /* Interior radial focus, or zero. */
    const FVM_GradientStop *stops; /* Ordered caller storage borrowed only during publication. */
    unsigned int count;        /* Number of valid stop entries. */
};


/* EN: Test whether a bounded script matrix can be inverted for sampling.
 * RU: Проверить, можно ли обратить матрицу с ограниченными значениями. */
bool fvm_movieclip_gradient_matrix_valid(const FVM_Affine &matrix);


/* [GC:] EN: Copy validated style into data. Preserve existing paths and publish atomically.
 * RU: Скопировать проверенный стиль в data целиком, сохранив существующие контуры. */
FVM_Result fvm_movieclip_publish_gradient(FVM_Object &data, const FVM_ClipGradient &style, bool stroke);


/* [GC:] Read immutable managed gradient data and draw with its composed matrix/color transform. */
FVM_Result fvm_movieclip_gradient_draw(FVM_Context *,
                                       FVM_Object *paint,
                                       const FVM_Affine &world,
                                       const FVM_Path *,
                                       FVM_RasterSurface *,
                                       const double multiply[4],
                                       const double add[4],
                                       int even_odd,
                                       double stroke_width = 0,
                                       FVM_StrokeCaps cap = FVM_STROKE_CAP_ROUND,
                                       unsigned join = FVM_STROKE_JOIN_ROUND, FVM_MovieRaster *recording = 0,
                                     double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT,
                                     const FVM_ProjectivePaintMap *projection = 0, bool outline_stroke = false);
/* Copy ActionScript gradient arguments into managed drawing state without borrowing arrays. */
FVM_Result
fvm_movieclip_gradient_begin(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
/* Copy a SWF8 stroke ramp while retaining the width established by lineStyle. */
FVM_Result
fvm_movieclip_line_gradient_begin(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
#endif
