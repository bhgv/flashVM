/* Copyright (c) 2026 bhgv
 * EN: C ABI for bounded device-space centerline projection.
 * RU: C ABI ограниченной проекции осевых линий в координаты устройства.
 */
#include "scene3d_device_plane.hpp"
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
