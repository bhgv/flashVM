/* Copyright (c) 2026 bhgv
 * EN: Independent affine and detached replay oracle for textured meshes.
 * RU: Независимый эталон affine и отложенного вывода текстурных mesh.
 */
#include "flashvm/graphics_mesh.h"
#include "../src/render/movie_raster.hpp"
#include <cstdio>
#include <cstring>

namespace
{
struct OwnedMesh
{
    FVM_GraphicsMesh *value;
    OwnedMesh() : value(0) {}
    ~OwnedMesh() { fvm_graphics_mesh_destroy(value); }
};

struct OwnedMovie
{
    FVM_MovieRaster *value;
    OwnedMovie() : value(0) {}
    ~OwnedMovie() { fvm_movie_raster_destroy(value); }
};

bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "mesh record: %s\n", description);
    }
    return good;
}


/* EN: Mirror and translate a copied quad without reapplying local culling.
 * RU: Отразить и перенести копию quad без повторения локального culling. */
bool affine(OwnedMesh &mesh)
{
    const double xy[] = {0, 0, 4, 0, 0, 4, 4, 4};
    const long indices[] = {0, 1, 2, 1, 2, 3};
    const double uv[] = {0, 0, 1, 0, 0, 1, 1, 1};
    const FVM_Affine mirror = {-1, 0, 0, 1, 6, 1};
    OwnedMesh local;
    FVM_GraphicsMeshTriangle triangle;
    FVM_GraphicsMeshSample sample;
    if (!check(fvm_graphics_mesh_build(xy, 8, indices, 6, uv, 8,
        FVM_GRAPHICS_MESH_CULL_NONE, 10, &local.value) == FVM_OK &&
        fvm_graphics_mesh_copy_affine(local.value, &mirror, &mesh.value) == FVM_OK &&
        fvm_graphics_mesh_count(mesh.value) == 2 &&
        fvm_graphics_mesh_get(mesh.value, 0, &triangle) == FVM_OK &&
        triangle.area2 == -16 && triangle.source_triangle == 0 &&
        triangle.vertices[1].index == 1 && triangle.vertices[1].x == 2 &&
        triangle.vertices[1].y == 1 && triangle.vertices[1].u == 1 &&
        fvm_graphics_mesh_sample(mesh.value, 0, 5, 2, &sample) == FVM_OK &&
        sample.inside && sample.u == 0.25 && sample.v == 0.25, "affine mirror and stable indices"))
    {
        return false;
    }
    const FVM_Affine outside = {1, 0, 0, 1, 1000000, 0};
    FVM_GraphicsMesh *before = mesh.value;
    OwnedMesh flat;
    const FVM_Affine collapse = {0, 0, 0, 1, 0, 0};
    return check(fvm_graphics_mesh_copy_affine(local.value, &outside, &mesh.value) == FVM_INVALID_ARGUMENT &&
        mesh.value == before && fvm_graphics_mesh_copy_affine(local.value, &collapse, &flat.value) == FVM_OK &&
        fvm_graphics_mesh_count(flat.value) == 0, "bounded failure atomic and collapsed triangles");
}

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
/* EN: Capture texture bytes and detached triangles, then release author data.
 * RU: Скопировать texture и независимые треугольники, освободить исходные данные. */
bool replay(OwnedMesh &mesh)
{
    unsigned char texels[] = {
        255, 0, 0, 255, 0, 255, 0, 255,
        0, 0, 255, 255, 255, 255, 0, 255
    };
    unsigned char expected[8 * 8 * 4], actual[sizeof(expected)], masked[sizeof(expected)];
    FVM_RasterSurface src = {texels, 2, 2, 8};
    FVM_RasterSurface reference = {expected, 8, 8, 32};
    FVM_RasterSurface output = {actual, 8, 8, 32};
    FVM_RasterSurface clipped = {masked, 8, 8, 32};
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    FVM_BitmapPaint paint;
    fvm_bitmap_paint_init(&paint);
    paint.source = &src;
    paint.repeat = 0;
    std::memset(expected, 0, sizeof(expected));
    if (!check(fvm_graphics_mesh_draw(mesh.value, &reference, transparent, &paint, 32) == FVM_OK,
        "direct oracle"))
    {
        return false;
    }
    /* EN: Check all 64 pixels independently, including mirrored quadrants.
     * RU: Проверить все 64 пикселя независимо, включая отражённые квадранты. */
    for (unsigned int y = 0; y < 8; ++y)
    {
        for (unsigned int x = 0; x < 8; ++x)
        {
            const bool inside = x >= 2 && x < 6 && y >= 1 && y < 5;
            const size_t texel = ((y >= 3 ? 2 : 0) + (x < 4 ? 1 : 0)) * 4;
            const unsigned char zero[4] = {0, 0, 0, 0};
            if (std::memcmp(expected + y * 32 + x * 4, inside ? texels + texel : zero, 4))
            {
                return check(false, "independent mirrored quadrant");
            }
        }
    }

    OwnedMovie job, masked_job;
    job.value = fvm_movie_raster_create(8, 8, transparent);
    masked_job.value = fvm_movie_raster_create(8, 8, transparent);
    if (!job.value || !masked_job.value)
    {
        return false;
    }
    const size_t before = fvm_movie_raster_available(job.value);
    paint.smoothing = 2;
    if (!check(fvm_movie_raster_mesh(job.value, mesh.value, transparent, &paint, 32) == FVM_INVALID_ARGUMENT &&
        fvm_movie_raster_count(job.value) == 0 && fvm_movie_raster_available(job.value) == before,
        "invalid style publishes nothing"))
    {
        return false;
    }
    paint.smoothing = 0;
    if (!check(fvm_movie_raster_mesh(job.value, mesh.value, transparent, &paint, 32) == FVM_OK &&
        fvm_movie_raster_count(job.value) == 1 && fvm_movie_raster_available(job.value) < before,
        "detached mesh charge"))
    {
        return false;
    }

    /* EN: A cropped geometric mask forces an integer tile-origin shift.
     * RU: Ограниченная геометрическая маска вызывает целый сдвиг начала плитки. */
    const double mask_xy[] = {3, 2, 5, 2, 3, 4, 5, 4};
    const long mask_indices[] = {0, 1, 2, 1, 2, 3};
    OwnedMesh mask;
    FVM_MovieRaster *silhouette = 0, *content = 0;
    const FVM_PathBounds crop = {3, 2, 5, 4};
    if (!check(fvm_graphics_mesh_build(mask_xy, 8, mask_indices, 6, 0, 0,
        FVM_GRAPHICS_MESH_CULL_NONE, 10, &mask.value) == FVM_OK &&
        fvm_movie_raster_mask(masked_job.value, &silhouette, true) == FVM_OK &&
        fvm_movie_raster_mesh(silhouette, mask.value, transparent, 0, 8) == FVM_OK &&
        fvm_movie_raster_masked_region(masked_job.value, silhouette, &crop, &content) == FVM_OK &&
        fvm_movie_raster_mesh(content, mesh.value, transparent, &paint, 32) == FVM_OK,
        "cropped mesh group"))
    {
        return false;
    }
    std::memset(texels, 0, sizeof(texels));
    fvm_graphics_mesh_destroy(mesh.value);
    mesh.value = 0;
    fvm_graphics_mesh_destroy(mask.value);
    mask.value = 0;

    if (!check(fvm_movie_raster_draw(job.value, &output) == FVM_OK &&
        !std::memcmp(expected, actual, sizeof(actual)), "detached equals direct after source release") ||
        !check(fvm_movie_raster_draw(masked_job.value, &clipped) == FVM_OK,
        "shifted cropped mask replay"))
    {
        return false;
    }
    for (unsigned int y = 0; y < 8; ++y)
    {
        for (unsigned int x = 0; x < 8; ++x)
        {
            const bool inside = x >= 3 && x < 5 && y >= 2 && y < 4;
            const unsigned char zero[4] = {0, 0, 0, 0};
            const size_t offset = y * 32 + x * 4;
            if (std::memcmp(masked + offset, inside ? expected + offset : zero, 4))
            {
                return check(false, "shifted crop pixel");
            }
        }
    }
    return true;
}
#else
bool replay(OwnedMesh &mesh)
{
    unsigned char pixels[8 * 8 * 4];
    FVM_RasterSurface output = {pixels, 8, 8, 32};
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    OwnedMovie job;
    job.value = fvm_movie_raster_create(8, 8, transparent);
    return check(job.value && fvm_movie_raster_mesh(job.value, mesh.value, transparent, 0, 32) == FVM_OK &&
        fvm_movie_raster_draw(job.value, &output) == FVM_UNSUPPORTED, "no-graphics replay gate");
}
#endif
}

int main()
{
    OwnedMesh mesh;
    return affine(mesh) && replay(mesh) ? 0 : 1;
}
