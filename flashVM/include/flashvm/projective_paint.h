/* Copyright (c) 2026 bhgv
 * EN: Device-to-local perspective sampling for retained path paints.
 * RU: Перспективная выборка из устройства в локальные координаты заливки.
 */
#ifndef FLASHVM_PROJECTIVE_PAINT_H
#define FLASHVM_PROJECTIVE_PAINT_H
#include "flashvm/scene3d.h"
#include "flashvm/bitmap_paint.h"
#include "flashvm/gradient.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* EN: Own a numeric inverse homography, independent of the VM/host.
 * Prepare once, copy by value; do not modify the coefficients.
 * RU: Собственная численная обратная гомография без VM/хоста.
 * Подготовить один раз, копировать по значению; не менять коэффициенты. */
typedef struct FVM_ProjectivePaintMap
{
    double inverse[3][3];
    double depth_scale;
    double near_depth;
} FVM_ProjectivePaintMap;

/* EN: Prepare an inverse mapping from device to local pixels. The world/camera
 * and host affine are borrowed. A collapsed plane returns FVM_NOT_FOUND.
 * Invalid data leaves out unchanged; no allocation.
 * RU: Подготовить отображение из устройства в локальные пиксели.
 * World/camera и affine хоста заимствованы. Вырождение — FVM_NOT_FOUND.
 * Неверные входы сохраняют out; без выделения памяти. */
FVM_API FVM_Result fvm_projective_paint_map_prepare(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device,
    double near_depth, FVM_ProjectivePaintMap *out);

/* EN: Invert one pixel center; FVM_NOT_FOUND denotes a hidden or horizon
 * sample. On error preserve both distinct outputs.
 * RU: Обратить центр пикселя; FVM_NOT_FOUND означает скрытую точку или горизонт.
 * При ошибке оба разных выхода неизменны. */
FVM_API FVM_Result fvm_projective_paint_map_sample(const FVM_ProjectivePaintMap *map,
    double x, double y, double *local_x, double *local_y);

/* EN: Paint an already projected fill path. Its coordinates are target
 * pixels, and the style matrix maps source coordinates to local pixels.
 * offset_x/y are the signed device origin of the target relative to the map.
 * Hidden pixel centers are transparent, like clipped geometry. All inputs
 * are borrowed; no writes on malformed parameters/preparation failure.
 * RU: Рисовать уже проецируемый контур заливки в пикселях target.
 * Матрица стиля отображает источник в локальные пиксели. offset_x/y —
 * знаковый сдвиг начала target относительно map. Скрытые центры прозрачны.
 * Входы заимствованы; при неверных параметрах/подготовке нет записи. */
FVM_API FVM_Result fvm_path_draw_projective_bitmap(const FVM_Path *path,
    FVM_RasterSurface *target, const FVM_BitmapPaint *paint,
    const FVM_ProjectivePaintMap *map, int offset_x, int offset_y,
    int even_odd, int antialias);

FVM_API FVM_Result fvm_path_draw_projective_gradient(const FVM_Path *path,
    FVM_RasterSurface *target, const FVM_Gradient *paint,
    const FVM_ProjectivePaintMap *map, int offset_x, int offset_y,
    int even_odd, unsigned spread, unsigned interpolation, double focal, int antialias);

#ifdef __cplusplus
}
#endif
#endif
