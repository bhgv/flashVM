/* FlashVM: private per-paint cap/join selectors, matching supported SWF LINESTYLE2 values. */
#ifndef FVM_RENDER_STROKE_CONSTANTS_H
#define FVM_RENDER_STROKE_CONSTANTS_H /* Include guard for private stroke selectors. */
/* Round cap extends a semicircle beyond each endpoint. */
#define FVM_STROKE_CAP_ROUND 0U
/* Butt cap ends at the endpoint without an extension. */
#define FVM_STROKE_CAP_BUTT 1U
/* Square cap extends half the stroke width beyond each endpoint. */
#define FVM_STROKE_CAP_SQUARE 2U
/* Round join fills the outer turn with a circular arc. */
#define FVM_STROKE_JOIN_ROUND 0U
/* Bevel join connects the outer edges with a straight segment. */
#define FVM_STROKE_JOIN_BEVEL 1U
/* Miter join follows the outer edges up to its configured limit. */
#define FVM_STROKE_JOIN_MITER 2U
#define FVM_STROKE_MITER_MIN_LIMIT 1.0         /* Ratios below one use the minimum limit. */
#define FVM_STROKE_MITER_DEFAULT_LIMIT 3.0     /* Default supplied by ActionScript lineStyle. */
#define FVM_STROKE_MITER_MAX_LIMIT 255.99609375 /* Largest unsigned 8.8 value in an authored stroke. */
/* Conservative axis expansion for square caps on curves: half-width times sqrt(2). */
#define FVM_STROKE_SQUARE_BOUND_FACTOR 1.4142135623730951
#define FVM_STROKE_SCALE_NORMAL 0U       /* Scale the thickness with the display transform. */
#define FVM_STROKE_NO_VERTICAL_SCALE 1U  /* Suppress the vertical scale component. */
#define FVM_STROKE_NO_HORIZONTAL_SCALE 2U /* Suppress the horizontal scale component. */
#define FVM_STROKE_SCALE_NONE 3U         /* Preserve the supplied device-space thickness. */
#define FVM_STROKE_HINT_WIDTH_BIAS 0.125 /* Advance to the next whole pixel within one eighth of a pixel. */
#endif
