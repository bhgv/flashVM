/* Copyright (c) 2027 bhgv
 * EN: Retained model construction and transactional publication shared by
 * AS3 setModel3D and the native GLB adapter.
 * RU: Построение и транзакционная публикация модели для AS3 setModel3D и GLB.
 */
#include "bitmap_preview_model.hpp"
#include <cmath>


/* EN/RU: Contract/Договор — bitmap_preview_model.hpp. */
void fvm_preview_face(const FvmPreviewPoint *points, const size_t *indices,
    unsigned long rgb, FvmPreviewVertex *out)
{
    const double *a = points[indices[0]].values;
    const double *b = points[indices[1]].values;
    const double *c = points[indices[2]].values;
    const double u[3] = {b[0]-a[0], b[1]-a[1], b[2]-a[2]};
    const double v[3] = {c[0]-a[0], c[1]-a[1], c[2]-a[2]};
    const double n[3] = {u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]};
    const double length = std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
    for (unsigned int i = 0; i < 3; ++i)
    {
        for (unsigned int j = 0; j < 3; ++j)
        {
            out[i].position[j] = static_cast<float>(points[indices[i]].values[j]);
            out[i].normal[j] = length > 0 ? static_cast<float>(n[j]/length) : 0.0f;
            out[i].color[j] = static_cast<float>((rgb >> ((2U-j)*8U)) & 255U);
        }
    }
}


/* EN/RU: Contract/Договор — bitmap_preview_model.hpp. */
void fvm_preview_commit_model(FVM_Context &owner, FVM_BitmapState &bitmap,
    fvm_detail::vector<FvmPreviewVertex> &vertices,
    fvm_detail::vector<uint16_t> &corner_points, fvm_detail::vector<uint16_t> &first_corners)
{
    /* EN: Retain a map only when it saves at least one quarter of projections.
     * RU: Сохранять карту только если можно пропустить минимум четверть проекций. */
    fvm_detail::vector<FvmPreviewProjected> projection;
    if (first_corners.size()*4U <= vertices.size()*3U)
    {
        projection.resize(first_corners.size());
    }
    else
    {
        fvm_detail::vector<uint16_t> empty_indices, empty_corners;
        corner_points.swap(empty_indices);
        first_corners.swap(empty_corners);
    }
    bitmap.skin.reset();
    bitmap.preview_layer = 0;
    bitmap.preview_vertices.swap(vertices);
    bitmap.preview_corner_points.swap(corner_points);
    bitmap.preview_first_corners.swap(first_corners);
    bitmap.preview_projection.swap(projection);
    bitmap.preview_revision = bitmap.preview_vertices.empty() ? 0 : owner.stage3d_host.next_preview_revision();
}
