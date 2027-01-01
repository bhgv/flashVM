/* Copyright (c) 2027 bhgv
 * EN: Share the checked camera and mesh between AS3 and the display owner.
 * RU: Сохранить результат проверки камеры и сетки между AS3 и выводом.
 */
#ifndef FVM_PREVIEW_ADMISSION_HPP
#define FVM_PREVIEW_ADMISSION_HPP
#include "preview_bounds.hpp"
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
}
#endif
