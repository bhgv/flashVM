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
/* EN: Canonical endpoint order makes shared-edge signs exact opposites,
 * even when cancellation is rounded differently by the target CPU.
 * RU: Канонический порядок концов даёт точно противоположные знаки
 * общего ребра даже при разных округлениях на целевых CPU. */
inline double fvm_graphics_mesh_edge(const FVM_GraphicsMeshVertex &a,
    const FVM_GraphicsMeshVertex &b, double x, double y)
{
    const bool reverse = a.x > b.x || (a.x == b.x && a.y > b.y);
    const FVM_GraphicsMeshVertex &first = reverse ? b : a;
    const FVM_GraphicsMeshVertex &last = reverse ? a : b;
    const double value = (last.x - first.x) * (y - first.y) -
        (last.y - first.y) * (x - first.x);
    return reverse ? -value : value;
}

#endif
