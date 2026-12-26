/* Copyright (c) 2026 bhgv
 * EN: Compose spatial display transforms and map between a local plane and the Stage.
 * RU: Составлять пространственные преобразования и связывать локальную плоскость со сценой.
 */
#ifndef FVM_AVM2_SCENE3D_MATH_HPP
#define FVM_AVM2_SCENE3D_MATH_HPP
#include "matrix3d_math.hpp"
#include "flashvm/scene3d.h"

namespace fvm_avm2
{


/* EN: Provide a camera in the same pixel space as the transformed display.
 * Its eye is at (x, y, -focal). The caller supplies the Stage-dependent distance.
 * RU: Описать камеру в тех же пиксельных координатах, что и преобразованный объект.
 * Глаз находится в (x, y, -focal). Расстояние задаёт вызывающий код с учётом размера сцены. */
struct Scene3DCamera
{
    double x;     /* EN: Horizontal projection center in pixels. / RU: Горизонтальный центр в пикселях. */
    double y;     /* EN: Vertical projection center in pixels. / RU: Вертикальный центр в пикселях. */
    double focal; /* EN: Positive focal distance in pixels. / RU: Положительное фокусное расстояние в пикселях. */
};


/* EN: Embed local in a 3D hierarchy without changing depth. Pure 2D trees retain their affine path.
 * RU: Включить local в иерархию 3D без изменения глубины. Деревья 2D используют прежний аффинный путь. */
Matrix3DData scene3d_affine(const FVM_Affine &local);


/* EN: Return parent times local. The child's coordinates are transformed first, without projection.
 * RU: Вернуть произведение parent на local. Координаты потомка преобразуются первыми, без проекции. */
Matrix3DData scene3d_world(const Matrix3DData &parent, const Matrix3DData &local);


/* EN: Map world from the source's local frame into target's local frame. Both matrices share
 * a world space. A singular target or a nonfinite result returns false and leaves out untouched.
 * RU: Перевести точки из локальной системы источника world в локальную систему target через
 * общие мировые координаты. При вырождении цели или нечисловом результате сохранить out. */
bool scene3d_relative(const Matrix3DData &world, const Matrix3DData &target, Matrix3DData &out);


/* EN: Transform local xyz as a point and project about camera's center. Publish distinct x and y
 * only when both coordinates are finite and the point is strictly in front of the eye.
 * RU: Преобразовать локальную точку xyz и спроецировать относительно центра camera. Записать
 * разные выходы x и y лишь для конечных координат и точки строго перед глазом. */
bool scene3d_project(const Matrix3DData &world, const Scene3DCamera &camera,
                     const Vector3DData &local, double &x, double &y);


/* EN: Intersect the Stage ray through (x,y) with local z=0. Return xyz with w=0.
 * A collapsed projected plane, invalid camera or hidden intersection leaves local unchanged.
 * RU: Пересечь луч сцены через (x,y) с локальной плоскостью z=0. Вернуть xyz с w=0.
 * При вырожденной проекции, неверной камере или скрытом пересечении сохранить local. */
bool scene3d_unproject(const Matrix3DData &world, const Scene3DCamera &camera,
                       double x, double y, Vector3DData &local);
/* EN: Prepare a reusable projection of z=0 with the same eye/area tests.
 * RU: Подготовить повторно используемую проекцию z=0 с теми же проверками глаза и площади. */
bool scene3d_prepare_plane(const Matrix3DData &world, const Scene3DCamera &camera,
                           FVM_Scene3DPlane &out, bool require_area = true);


/* EN: Map points and bounds using only the prepared rows.
 * RU: Отобразить точки и границы, используя только подготовленные строки. */
bool scene3d_plane_project(const FVM_Scene3DPlane &plane, double x, double y,
                           double &out_x, double &out_y);
bool scene3d_plane_unproject(const FVM_Scene3DPlane &plane, double x, double y,
                             double &out_x, double &out_y);
FVM_Result scene3d_plane_bounds(const FVM_Scene3DPlane &plane, const FVM_PathBounds &local,
                                FVM_PathBounds &out);
/* EN: Clip in local coordinates against homogeneous depth and Stage edges.
 * RU: Отсечь в локальных координатах по однородной глубине и краям сцены. */
FVM_Result scene3d_clip_rect(const FVM_Scene3DPlane &plane, const FVM_PathBounds &local,
                              const FVM_PathBounds &viewport, double near_depth,
                              FVM_Scene3DClippedRect &out);
/* EN: Build a bounded projected fill path from a forward plane snapshot.
 * RU: Построить ограниченный путь заливки по снимку прямой проекции. */
FVM_Result scene3d_project_fill_path(const FVM_Scene3DPlane &plane, const FVM_Path &local,
                                     const FVM_PathBounds &viewport, double near_depth,
                                     double tolerance, unsigned long max_work, FVM_Path **out);
/* EN: Same bounded projection as fill, but do not close open contours.
 * RU: Та же ограниченная проекция, но не замыкать открытые контуры. */
FVM_Result scene3d_project_centerline(const FVM_Scene3DPlane &plane, const FVM_Path &local,
    const FVM_PathBounds &viewport, double near_depth, double tolerance,
    unsigned long max_work, FVM_Path **out);
}
#endif
