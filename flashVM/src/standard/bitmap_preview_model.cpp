/* Copyright (c) 2027 bhgv
 * EN: Retained model construction and transactional publication shared by
 * AS3 setModel3D and the native GLB adapter.
 * RU: Построение и транзакционная публикация модели для AS3 setModel3D и GLB.
 */
#include "bitmap_preview_model.hpp"
#include <cmath>
#include <algorithm>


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
    fvm_detail::vector<uint32_t> &corner_points, fvm_detail::vector<uint32_t> &first_corners)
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
        fvm_detail::vector<uint32_t> empty_indices, empty_corners;
        corner_points.swap(empty_indices);
        first_corners.swap(empty_corners);
    }
    bitmap.skin.reset();
    bitmap.preview_layer = 0;
    bitmap.preview_admission = 0;
    bitmap.preview_vertices.swap(vertices);
    bitmap.preview_corner_points.swap(corner_points);
    bitmap.preview_first_corners.swap(first_corners);
    bitmap.preview_projection.swap(projection);
    bitmap.preview_revision = bitmap.preview_vertices.empty() ? 0 : owner.stage3d_host.next_preview_revision();
}


/* EN: Keep the AS3 accumulation order. Reject invalid influences before indexing
 * the palette. The caller also checks the final radius, including NaN and overflow.
 * RU: Сохранить порядок сложений AS3. Проверить веса до обращения к матрицам.
 * Вызывающий код проверяет итоговый радиус, включая NaN и переполнение. */
bool fvm_skin_point(double *point, const double *links, unsigned long length,
    const fvm_detail::vector<SkinTransform> &palette)
{
    if (!length || length % 2)
    {
        return false;
    }
    double result[3] = {};
    double sum = 0;
    for (unsigned long i = 0; i < length; i += 2)
    {
        const double id = links[i];
        const double weight = links[i+1];
        if (!(id >= 0 && id < palette.size() && std::floor(id) == id && weight >= 0 && weight <= 1))
        {
            return false;
        }
        sum += weight;
        const double *m = palette[static_cast<size_t>(id)].v;
        const double x = point[0] - m[9], y = point[1] - m[10], z = point[2] - m[11];
        for (unsigned int j = 0; j < 3; ++j)
        {
            const double *row = m + 3*j;
            result[j] += (row[0]*x + row[1]*y + row[2]*z + m[12+j])*weight;
        }
    }
    std::copy(result, result+3, point);
    return sum >= 1 && sum <= FVM_SKIN_MAX_SUM;
}


/* EN: Build the reference pose on demand. Leave bitmap untouched on rejection.
 * RU: Построить эталонную позу по запросу, при отказе не менять bitmap. */
bool fvm_materialize_skin(FVM_BitmapState *bitmap, const fvm_detail::vector<SkinTransform> &palette)
{
    FvmBitmapSkin &skin = bitmap->skin;
    fvm_detail::vector<FvmPreviewPoint> points(skin.points.size());
    for (size_t i = 0; i < skin.points.size(); ++i)
    {
        const FvmSkinPoint &p = skin.points[i];
        double *v = points[i].values;
        std::copy(p.rest, p.rest+3, v);
        if (!fvm_skin_point(v, p.links, p.length, palette) ||
            !(v[0]*v[0]+v[1]*v[1]+v[2]*v[2] <= FVM_PREVIEW_RADIUS*FVM_PREVIEW_RADIUS))
        {
            return false;
        }
    }
    fvm_detail::vector<FvmPreviewVertex> vertices(skin.faces.size()*3U);
    for (size_t i = 0; i < skin.faces.size(); ++i)
    {
        const FvmSkinFace &face = skin.faces[i];
        fvm_preview_face(points.begin(), face.indices, face.rgb, vertices.begin()+3*i);
    }
    bitmap->preview_admission = 0;
    bitmap->preview_vertices.swap(vertices);
    skin.palette.clear();
    skin.boxes.clear();
    return true;
}
