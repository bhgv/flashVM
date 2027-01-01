/* Copyright (c) 2027 bhgv
 * EN: Share the checked camera and mesh between AS3 and the display owner.
 * RU: Сохранить результат проверки камеры и сетки между AS3 и выводом.
 */
#ifndef FVM_PREVIEW_ADMISSION_HPP
#define FVM_PREVIEW_ADMISSION_HPP
#include "preview_bounds.hpp"
#include "preview_skin_bounds.hpp"
#include "../standard/bitmap_preview_model.hpp"
#include "../standard/bitmap_state.hpp"
#include <cstring>

namespace fvm_preview
{


/* [GC:] EN: Borrow immutable corners and per-bitmap projection scratch.
 * Use the same point map for direct presentation and pixel rendering.
 * RU: Заимствовать неизменяемые углы и рабочий буфер проекций растра.
 * Для прямого показа и растра использовать одну карту точек. */
inline unsigned long mesh_samples(FVM_BitmapState &bitmap, const FvmPreviewCamera &camera,
    bool wire, FvmPreviewRect &region)
{
    const FvmPreviewVertex *vertices = bitmap.preview_vertices.begin();
    const size_t count = bitmap.preview_vertices.size();
    return bitmap.preview_projection.empty() ?
        samples(camera, vertices, count, bitmap.width, bitmap.height, wire, region) :
        samples_indexed(camera, vertices, count, bitmap.preview_corner_points.begin(),
            bitmap.preview_first_corners.begin(), bitmap.preview_projection.size(),
            bitmap.preview_projection.begin(), bitmap.width, bitmap.height, wire, region);
}


/* [GC:] EN: The owner-local revision identifies the immutable mesh and pose.
 * Compare all five validated camera values and the mode. Never transfer an
 * admission across bitmaps, edits, materialization or ticket exhaustion.
 * RU: Локальная ревизия определяет неизменяемую сетку и позу. Сверить все
 * пять проверенных полей камеры и режим. Не переносить допуск между растрами,
 * после записи, вывода в пиксели или исчерпания номеров. */
inline bool already_admitted(const FVM_BitmapState &bitmap, const double *pose, bool wire)
{
    return bitmap.preview_layer == (wire ? 2 : 1) && bitmap.preview_admission &&
        bitmap.preview_admission == bitmap.preview_revision && !bitmap.preview_materialized &&
        !std::memcmp(bitmap.preview_pose, pose, sizeof(bitmap.preview_pose));
}


/* EN: Keep the exact raster fallback separate from rejected skin input.
 * RU: Различать переход к точной растеризации и ошибочные данные скелета. */
enum DirectAdmission
{
    DirectReady,   /* Within coverage budget / Покрытие в пределах бюджета. */
    DirectRaster,  /* Use the pixel path / Вывод через пиксели. */
    DirectInvalid  /* Invalid skin weights / Некорректные веса. */
};


/* [GC:] EN: Run after camera validation and work accounting. A repeated
 * submission can skip even the first projection. A changed pose with loose
 * skin bounds still falls back to the exact geometry before deciding.
 * RU: Вызывать после проверки камеры и учёта работы. Для повторного показа
 * не нужна и первая проекция. При смене позы и грубой оценке скелета
 * по-прежнему проверять точную геометрию до принятия решения. */
inline DirectAdmission admit_direct(FVM_BitmapState &bitmap, const double *pose,
    const FvmPreviewCamera &camera, bool wire)
{
    if (already_admitted(bitmap, pose, wire))
    {
        return DirectReady;
    }
    FvmPreviewRect region = {0, 0, 0, 0};
    if (!bitmap.skin.palette.empty())
    {
        if (skin_samples(bitmap.skin, camera, bitmap.width, bitmap.height, wire, region) <=
            FVM_GRAPHICS_DRAW_MAX_SAMPLES)
        {
            return DirectReady;
        }
        if (!fvm_materialize_skin(&bitmap, bitmap.skin.palette))
        {
            return DirectInvalid;
        }
    }
    return mesh_samples(bitmap, camera, wire, region) <= FVM_GRAPHICS_DRAW_MAX_SAMPLES ?
        DirectReady : DirectRaster;
}
}
#endif
