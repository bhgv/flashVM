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

#endif
