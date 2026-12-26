/* Copyright (c) 2026 bhgv
 * EN: Inverse homography for shared perspective paint sampling.
 * RU: Обратная гомография для общей перспективной выборки заливки.
 */
#include "projective_paint_internal.hpp"
#include "scene3d_device_plane.hpp"
#include <cmath>
#include <limits>

namespace
{
bool finite_value(double value)
{
    return std::fabs(value) <= std::numeric_limits<double>::max();
}

double dot(const double row[3], double x, double y)
{
    return row[0] * x + row[1] * y + row[2];
}
}


/* EN/RU: See projective_paint_internal.hpp. / См. projective_paint_internal.hpp. */
bool fvm_projective_paint_map_valid(const FVM_ProjectivePaintMap &map)
{
    if (!finite_value(map.depth_scale) || !(map.depth_scale > 0) ||
        !finite_value(map.near_depth) || !(map.near_depth > 0))
    {
        return false;
    }
    for (unsigned i = 0; i < 3; ++i)
    {
        for (unsigned j = 0; j < 3; ++j)
        {
            if (!finite_value(map.inverse[i][j]))
            {
                return false;
            }
        }
    }
    return true;
}


/* EN/RU: See projective_paint.h. / См. projective_paint.h. */
extern "C" FVM_Result fvm_projective_paint_map_prepare(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device,
    double near_depth, FVM_ProjectivePaintMap *out)
{
    if (!out || !finite_value(near_depth) || !(near_depth > 0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Scene3DPlane plane;
    const FVM_Result result = fvm_scene3d_device_plane(world, camera, stage_to_device, plane);
    if (result != FVM_OK)
    {
        return result;
    }
    double h[3][3], scale = 0;
    for (unsigned j = 0; j < 3; ++j)
    {
        h[0][j] = plane.x_numerator[j];
        h[1][j] = plane.y_numerator[j];
        h[2][j] = plane.w[j] + plane.scaled_z[j];
        for (unsigned i = 0; i < 3; ++i)
        {
            const double magnitude = std::fabs(h[i][j]);
            if (magnitude > scale)
            {
                scale = magnitude;
            }
        }
    }
    if (!scale || !finite_value(scale))
    {
        return scale ? FVM_INVALID_ARGUMENT : FVM_NOT_FOUND;
    }
    /* EN: Scale rows together before forming cofactors. Compare determinant
     * against the actual expansion magnitudes, not a fixed epsilon: a tiny
     * but well-defined transform or a large translation may still be valid.
     * RU: Масштабировать строки общим числом до вычисления дополнений.
     * Сравнить определитель с модулями разложения, не с фиксированным epsilon:
     * малый корректный масштаб или большой перенос могут быть допустимы. */
    for (unsigned i = 0; i < 3; ++i)
    {
        for (unsigned j = 0; j < 3; ++j)
        {
            h[i][j] /= scale;
        }
    }
    FVM_ProjectivePaintMap map;
    for (unsigned i = 0; i < 3; ++i)
    {
        for (unsigned j = 0; j < 3; ++j)
        {
            const unsigned a = (i + 1) % 3, b = (i + 2) % 3;
            const unsigned c = (j + 1) % 3, d = (j + 2) % 3;
            map.inverse[j][i] = h[a][c] * h[b][d] - h[a][d] * h[b][c];
        }
    }
    const double a = h[0][0] * map.inverse[0][0];
    const double b = h[0][1] * map.inverse[1][0];
    const double c = h[0][2] * map.inverse[2][0];
    const double det = a + b + c;
    if (!(std::fabs(det) > 64 * std::numeric_limits<double>::epsilon() *
            (std::fabs(a) + std::fabs(b) + std::fabs(c))))
    {
        return FVM_NOT_FOUND;
    }
    for (unsigned i = 0; i < 3; ++i)
    {
        for (unsigned j = 0; j < 3; ++j)
        {
            map.inverse[i][j] /= det;
        }
    }
    map.depth_scale = scale;
    map.near_depth = near_depth;
    if (!fvm_projective_paint_map_valid(map))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = map;
    return FVM_OK;
}


/* EN/RU: See projective_paint_internal.hpp. / См. projective_paint_internal.hpp. */
bool fvm_projective_paint_local(const FVM_ProjectivePaintMap &map,
    double x, double y, double &local_x, double &local_y)
{
    const double w = dot(map.inverse[2], x, y);
    if (!(w > 0) || !finite_value(w))
    {
        return false;
    }
    const double depth = map.depth_scale / w;
    if (!finite_value(depth) || depth < map.near_depth)
    {
        return false;
    }
    const double lx = dot(map.inverse[0], x, y) / w;
    const double ly = dot(map.inverse[1], x, y) / w;
    if (!(std::fabs(lx) <= 1000000 && std::fabs(ly) <= 1000000))
    {
        return false;
    }
    local_x = lx;
    local_y = ly;
    return true;
}


/* EN/RU: See projective_paint.h. / См. projective_paint.h. */
extern "C" FVM_Result fvm_projective_paint_map_sample(const FVM_ProjectivePaintMap *map,
    double x, double y, double *local_x, double *local_y)
{
    if (!map || !local_x || !local_y || local_x == local_y ||
        !finite_value(x) || !finite_value(y) || !fvm_projective_paint_map_valid(*map))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_projective_paint_local(*map, x, y, *local_x, *local_y) ? FVM_OK : FVM_NOT_FOUND;
}
