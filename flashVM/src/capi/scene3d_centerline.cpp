/* Copyright (c) 2026 bhgv
 * EN: C ABI for bounded device-space centerline projection.
 * RU: C ABI ограниченной проекции осевых линий в координаты устройства.
 */
#include "scene3d_device_plane.hpp"
#include "flashvm/stroke_outline.h"
#include "../render/stroke_constants.h"
#include "../avm2/scene3d_math.hpp"


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_project_centerline_device(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device,
    const FVM_Path *local, const FVM_PathBounds *viewport, double near_depth,
    double tolerance, unsigned long max_work, FVM_Path **out)
{
    if (!local || !viewport || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Scene3DPlane plane;
    const FVM_Result status = fvm_scene3d_device_plane(world, camera, stage_to_device, plane);
    return status == FVM_OK ? fvm_avm2::scene3d_project_centerline(plane, *local,
        *viewport, near_depth, tolerance, max_work, out) : status;
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_screen_stroke_outline_device(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device,
    const FVM_Path *local, const FVM_PathBounds *viewport, double width,
    unsigned start_cap, unsigned end_cap, unsigned join, double miter_limit, FVM_Path **out)
{
    if (!viewport || !out || !(width > 0 && width <= 4096) ||
        !(miter_limit >= FVM_STROKE_MITER_MIN_LIMIT && miter_limit <= FVM_STROKE_MITER_MAX_LIMIT) ||
        !(viewport->x_min < viewport->x_max && viewport->y_min < viewport->y_max))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double pad = width * (miter_limit / 2 + 1) + 2;
    FVM_PathBounds expanded = *viewport;
    expanded.x_min -= pad;
    expanded.y_min -= pad;
    expanded.x_max += pad;
    expanded.y_max += pad;
    FVM_Path *centerline = 0;
    FVM_Result result = fvm_scene3d_project_centerline_device(world, camera, stage_to_device,
        local, &expanded, 1e-6, 0.125, FVM_SCENE3D_PROJECTED_PATH_MAX_WORK, &centerline);
    if (result == FVM_OK)
    {
        result = fvm_path_stroke_outline(centerline, width, start_cap, end_cap, join, miter_limit,
            0.03125, FVM_PATH_STROKE_OUTLINE_MAX_WORK, out);
    }
    fvm_path_destroy(centerline);
    return result;
}
