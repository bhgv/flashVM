/* Copyright (c) 2026 bhgv
 * EN: Shared texture validation for immediate and detached mesh raster.
 * RU: Общая проверка текстуры для непосредственного и независимого растра mesh.
 */
#ifndef FVM_GRAPHICS_MESH_INTERNAL_HPP
#define FVM_GRAPHICS_MESH_INTERNAL_HPP
#include "flashvm/graphics_mesh.h"

/* EN: Validate a borrowed mesh, bitmap style and UV availability.
 * RU: Проверить заимствованный mesh, стиль bitmap и наличие UV. */
FVM_Result fvm_graphics_mesh_validate_style(const FVM_GraphicsMesh *mesh, const FVM_BitmapPaint *bitmap);

/* EN: Evaluate coverage and optional texture interpolation using the very
 * same edge values. The public sample includes all edges; raster is top-left.
 * RU: Проверить покрытие и необязательную интерполяцию по одним и тем же
 * значениям рёбер. Публичная выборка включает все рёбра; растр — top-left. */
FVM_Result fvm_graphics_mesh_evaluate_triangle(const FVM_GraphicsMeshTriangle &shape,
    double x, double y, bool top_left, bool interpolate, FVM_GraphicsMeshSample &out);

#endif
