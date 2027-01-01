/* Copyright (c) 2027 bhgv
 * EN: Argument positions and capacity of direct numeric Graphics calls.
 * RU: Позиции аргументов и ёмкость прямых числовых вызовов Graphics.
 */
#ifndef FVM_AVM2_GRAPHICS_NUMERIC_H
#define FVM_AVM2_GRAPHICS_NUMERIC_H

#define FVM_GRAPHICS_NUMERIC_SLOTS 8U     /* Largest signature, drawRoundRectComplex. */
#define FVM_GRAPHICS_STROKE_SCALARS 3U    /* Arguments from hinting onward use ordinary coercion. */
#define FVM_GRAPHICS_CORNER_WIDTH 4U      /* Ellipse width in drawRoundRect. */
#define FVM_GRAPHICS_CORNER_HEIGHT 5U     /* Missing or NaN height inherits the width. */
#define FVM_GRAPHICS_MAX_UINT 4294967295.0 /* Exact upper bound for an already converted color. */

#endif
