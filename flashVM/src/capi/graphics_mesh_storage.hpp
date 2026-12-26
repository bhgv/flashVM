/* Copyright (c) 2026 bhgv
 * EN: Private owned triangle storage shared by local and projective decoding.
 * RU: Закрытое хранилище треугольников для локального и проективного декодирования.
 */
#ifndef FVM_GRAPHICS_MESH_STORAGE_HPP
#define FVM_GRAPHICS_MESH_STORAGE_HPP
#include "flashvm/graphics_mesh.h"
#include "../details/vector.hpp"


struct FVM_GraphicsMesh
{
    fvm_detail::vector<FVM_GraphicsMeshTriangle> triangles; /* EN: Painter order. / RU: Порядок рисования. */
};
#endif
