/* Copyright (c) 2026 bhgv
 * EN: Reuse the spatial numeric layer through a C89-compatible embedding ABI.
 * RU: Использовать общий пространственный числовой слой через ABI встраивания C89.
 */
#include "scene3d_device_plane.hpp"
#include "../avm2/scene3d_math.hpp"
#include <cmath>
#include <limits>

namespace
{
using namespace fvm_avm2;
/* EN: Detect a coefficient count mismatch at compilation. / RU: Проверить размер при компиляции. */
typedef char MatrixSizeCheck[FVM_SCENE3D_MATRIX_ELEMENTS == FVM_MATRIX3D_ELEMENTS ? 1 : -1];


/* EN: Check a finite numeric value without relying on C99 isfinite.
 * RU: Проверить конечность без зависимости от C99 isfinite. */
bool finite_value(double value)
{
    return std::fabs(value) <= std::numeric_limits<double>::max();
}


/* EN: Convert a public matrix to a validated independent numeric snapshot.
 * RU: Преобразовать открытую матрицу в проверяемую независимую числовую копию. */
bool import_matrix(const FVM_Scene3DMatrix *source, Matrix3DData &data)
{
    if (!source)
    {
        return false;
    }
    for (unsigned int i = 0; i < FVM_SCENE3D_MATRIX_ELEMENTS; ++i)
    {
        if (!finite_value(source->values[i]))
        {
            return false;
        }
        data.values[i] = source->values[i];
    }
    return true;
}


/* EN: Publish a finite matrix only after validating every component.
 * RU: Опубликовать конечную матрицу после проверки всех компонент. */
FVM_Result export_matrix(const Matrix3DData &data, FVM_Scene3DMatrix *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < FVM_SCENE3D_MATRIX_ELEMENTS; ++i)
    {
        if (!finite_value(data.values[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (unsigned int i = 0; i < FVM_SCENE3D_MATRIX_ELEMENTS; ++i)
    {
        out->values[i] = data.values[i];
    }
    return FVM_OK;
}
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_from_affine(const FVM_Affine *affine, FVM_Scene3DMatrix *out)
{
    if (!affine || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return export_matrix(scene3d_affine(*affine), out);
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_compose(const FVM_Scene3DMatrix *parent, const FVM_Scene3DMatrix *local,
                                          FVM_Scene3DMatrix *out)
{
    Matrix3DData p, l;
    if (!out || !import_matrix(parent, p) || !import_matrix(local, l))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return export_matrix(scene3d_world(p, l), out);
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_relative(const FVM_Scene3DMatrix *source, const FVM_Scene3DMatrix *target,
                                           FVM_Scene3DMatrix *out)
{
    Matrix3DData s, t, result;
    if (!out || !import_matrix(source, s) || !import_matrix(target, t) || !scene3d_relative(s, t, result))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return export_matrix(result, out);
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_project(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                          double x, double y, double z, double *out_x, double *out_y)
{
    Matrix3DData matrix;
    if (!camera || !out_x || !out_y || out_x == out_y || !import_matrix(world, matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Scene3DCamera view = {camera->x, camera->y, camera->focal};
    const Vector3DData local = {x, y, z, 0};
    return scene3d_project(matrix, view, local, *out_x, *out_y) ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_unproject(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                            double x, double y, double *out_x, double *out_y)
{
    Matrix3DData matrix;
    if (!camera || !out_x || !out_y || out_x == out_y || !import_matrix(world, matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Scene3DCamera view = {camera->x, camera->y, camera->focal};
    Vector3DData local;
    if (!scene3d_unproject(matrix, view, x, y, local))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out_x = local.x;
    *out_y = local.y;
    return FVM_OK;
}

/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_plane_prepare(const FVM_Scene3DMatrix *world,
                                                const FVM_Scene3DCamera *camera,
                                                FVM_Scene3DPlane *out)
{
    Matrix3DData matrix;
    if (!camera || !out || !import_matrix(world, matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Scene3DCamera view = {camera->x, camera->y, camera->focal};
    return scene3d_prepare_plane(matrix, view, *out) ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_plane_project(const FVM_Scene3DPlane *plane, double x, double y,
                                                double *out_x, double *out_y)
{
    if (!plane || !out_x || !out_y || out_x == out_y)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return scene3d_plane_project(*plane, x, y, *out_x, *out_y) ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_plane_unproject(const FVM_Scene3DPlane *plane, double x, double y,
                                                  double *out_x, double *out_y)
{
    if (!plane || !out_x || !out_y || out_x == out_y)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return scene3d_plane_unproject(*plane, x, y, *out_x, *out_y) ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_plane_bounds(const FVM_Scene3DPlane *plane,
                                               const FVM_PathBounds *local, FVM_PathBounds *out)
{
    if (!plane || !local || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return scene3d_plane_bounds(*plane, *local, *out);
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_project_bounds(const FVM_Scene3DMatrix *world,
                                                 const FVM_Scene3DCamera *camera,
                                                 const FVM_PathBounds *local, FVM_PathBounds *out)
{
    Matrix3DData matrix;
    if (!camera || !local || !out || !import_matrix(world, matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Scene3DCamera view = {camera->x, camera->y, camera->focal};
    FVM_Scene3DPlane plane;
    if (!scene3d_prepare_plane(matrix, view, plane, false))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return scene3d_plane_bounds(plane, *local, *out);
}

/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_rect(const FVM_Scene3DMatrix *world,
                                             const FVM_Scene3DCamera *camera,
                                             const FVM_PathBounds *local,
                                             const FVM_PathBounds *viewport, double near_depth,
                                             FVM_Scene3DClippedRect *out)
{
    Matrix3DData matrix;
    if (!camera || !local || !viewport || !out || !import_matrix(world, matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Scene3DCamera view = {camera->x, camera->y, camera->focal};
    FVM_Scene3DPlane plane;
    if (!scene3d_prepare_plane(matrix, view, plane, false))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return scene3d_clip_rect(plane, *local, *viewport, near_depth, *out);
}

/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_project_fill_path(const FVM_Scene3DMatrix *world,
                                                    const FVM_Scene3DCamera *camera,
                                                    const FVM_Path *local, const FVM_PathBounds *viewport,
                                                    double near_depth, double tolerance,
                                                    unsigned long max_work, FVM_Path **out)
{
    Matrix3DData matrix;
    if (!camera || !local || !viewport || !out || !import_matrix(world, matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Scene3DCamera view = {camera->x, camera->y, camera->focal};
    FVM_Scene3DPlane plane;
    if (!scene3d_prepare_plane(matrix, view, plane, false))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return scene3d_project_fill_path(plane, *local, *viewport, near_depth, tolerance, max_work, out);
}

/* EN/RU: See scene3d_device_plane.hpp. / См. scene3d_device_plane.hpp. */
FVM_Result fvm_scene3d_device_plane(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device, FVM_Scene3DPlane &out)
{
    Matrix3DData matrix;
    if (!camera || !stage_to_device || !import_matrix(world, matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Scene3DCamera view = {camera->x, camera->y, camera->focal};
    FVM_Scene3DPlane plane;
    if (!scene3d_prepare_plane(matrix, view, plane, false))
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: A post-division affine is linear in homogeneous numerator rows.
     * RU: Affine после деления линейна по однородным числителям. */
    for (unsigned int i = 0; i < 3; ++i)
    {
        const double x = plane.x_numerator[i], y = plane.y_numerator[i];
        const double depth = plane.w[i] + plane.scaled_z[i];
        plane.x_numerator[i] = stage_to_device->xx * x + stage_to_device->xy * y +
            stage_to_device->x0 * depth;
        plane.y_numerator[i] = stage_to_device->yx * x + stage_to_device->yy * y +
            stage_to_device->y0 * depth;
        if (!finite_value(plane.x_numerator[i]) || !finite_value(plane.y_numerator[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    out = plane;
    return FVM_OK;
}


/* EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_project_fill_path_device(const FVM_Scene3DMatrix *world,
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
    return status == FVM_OK ? scene3d_project_fill_path(plane, *local, *viewport,
        near_depth, tolerance, max_work, out) : status;
}
