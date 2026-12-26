/* Copyright (c) 2026 bhgv
 * EN: Verify perspective composition, clipping, source order and rejection without a VM.
 * RU: Проверить композицию перспективы, отсечение, порядок и ошибки без VM.
 */
#include "flashvm/graphics_mesh.h"
#include <cmath>
#include <cstdio>
#include <climits>
#include <limits>
#include <vector>

namespace
{
/* EN: Own the numeric mesh through all test outcomes.
 * RU: Владеть численным mesh при любом исходе теста. */
struct Owner
{
    FVM_GraphicsMesh *mesh; /* EN: Owned mesh. / RU: Собственный mesh. */
    Owner() : mesh(0) {}
    ~Owner()
    {
        fvm_graphics_mesh_destroy(mesh);
    }
private:
    Owner(const Owner &);
    Owner &operator=(const Owner &);
};


/* EN: Compare independent UV oracle at a device coordinate, across any fan triangles.
 * RU: Сравнить независимый эталон UV в координате устройства по всем треугольникам веера. */
bool sample(const FVM_GraphicsMesh *mesh, double x, double y, double u, double v)
{
    for (size_t i = 0; i < fvm_graphics_mesh_count(mesh); ++i)
    {
        FVM_GraphicsMeshSample s;
        const FVM_Result result = fvm_graphics_mesh_sample(mesh, i, x, y, &s);
        if (result != FVM_OK)
        {
            return false;
        }
        if (s.inside)
        {
            return std::fabs(s.u - u) < 1e-8 && std::fabs(s.v - v) < 1e-8;
        }
    }
    return false;
}


/* EN: Verify that projected UV and UVT equal the local interpolant at the
 * inverse homography point, even when clipped by host device bounds.
 * RU: Сверить проецированные UV и UVT с локальной интерполяцией в точке
 * обратной гомографии даже при отсечении границами устройства. */
bool composition()
{
    const FVM_Scene3DCamera camera = {0, 0, 100};
    const FVM_Affine host = {1.5, 0, 0, 1.25, 8, 7};
    const FVM_PathBounds bounds = {10, 10, 65, 75};
    const FVM_Scene3DMatrix world = {{1, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};
    const double xy[] = {0, 0, 100, 0, 0, 100};
    const double uv[] = {0, 0, 1, 0, 0, 1};
    const double uvt[] = {0, 0, 1, 1, 0, 2, 0, 1, 1};
    for (unsigned int components = 2; components <= 3; ++components)
    {
        Owner local, projected;
        if (fvm_graphics_mesh_build(xy, 6, 0, 0, components == 2 ? uv : uvt,
                components * 3, FVM_GRAPHICS_MESH_CULL_NONE, 10, &local.mesh) != FVM_OK ||
            fvm_graphics_mesh_project_device(local.mesh, &world, &camera, &host,
                &bounds, 1e-6, FVM_GRAPHICS_MESH_MAX_PROJECT_WORK, &projected.mesh) != FVM_OK)
        {
            return false;
        }
        /* EN: Local (25,25) -> stage (20,20) -> host (38,32).
         * RU: Локальная (25,25) -> сцена (20,20) -> хост (38,32). */
        if (!sample(projected.mesh, 38, 32, components == 2 ? 0.25 : 0.4,
                components == 2 ? 0.25 : 0.2))
        {
            return false;
        }
        bool generated = false;
        for (size_t i = 0; i < fvm_graphics_mesh_count(projected.mesh); ++i)
        {
            FVM_GraphicsMeshTriangle t;
            if (fvm_graphics_mesh_get(projected.mesh, i, &t) != FVM_OK ||
                t.source_triangle != 0 || t.uv_components != 3)
            {
                return false;
            }
            for (unsigned int j = 0; j < 3; ++j)
            {
                const FVM_GraphicsMeshVertex &v = t.vertices[j];
                if (!(v.x >= bounds.x_min && v.x <= bounds.x_max &&
                      v.y >= bounds.y_min && v.y <= bounds.y_max && v.t > 0 && v.t <= 1))
                {
                    return false;
                }
                generated = generated || v.index == ULONG_MAX;
            }
        }
        if (!generated)
        {
            return false;
        }
        FVM_GraphicsMesh *unchanged = projected.mesh;
        if (fvm_graphics_mesh_project_device(local.mesh, &world, &camera, &host,
                &bounds, 1e-6, 1, &unchanged) != FVM_UNSUPPORTED ||
            unchanged != projected.mesh)
        {
            return false;
        }
    }
    return true;
}


/* EN: Cross the near plane, preserve texture coordinates, reject bad inputs;
 * a fully hidden triangle produces an owned empty mesh.
 * RU: Пересечь near plane, сохранить UV, отвергнуть неверные вводы;
 * полностью скрытый треугольник даёт собственный пустой mesh. */
bool near_plane()
{
    const FVM_Scene3DCamera camera = {0, 0, 100};
    const FVM_Affine host = {1, 0, 0, 1, 0, 0};
    const FVM_PathBounds bounds = {-400, -400, 400, 400};
    FVM_Scene3DMatrix world = {{1, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};
    const double xy[] = {-150, 0, 50, 0, 50, 100};
    const double uv[] = {0, 0, 1, 0, 1, 1};
    Owner local, projected, hidden;
    if (fvm_graphics_mesh_build(xy, 6, 0, 0, uv, 6, FVM_GRAPHICS_MESH_CULL_NONE, 10, &local.mesh) != FVM_OK ||
        fvm_graphics_mesh_project_device(local.mesh, &world, &camera, &host,
            &bounds, 0.25, FVM_GRAPHICS_MESH_MAX_PROJECT_WORK, &projected.mesh) != FVM_OK ||
        fvm_graphics_mesh_count(projected.mesh) != 2 ||
        !sample(projected.mesh, -25.0 / 0.75, 20.0 / 0.75, 0.625, 0.2))
    {
        return false;
    }
    world.values[14] = -1000;
    if (fvm_graphics_mesh_project_device(local.mesh, &world, &camera, &host,
            &bounds, 0.25, FVM_GRAPHICS_MESH_MAX_PROJECT_WORK, &hidden.mesh) != FVM_OK ||
        fvm_graphics_mesh_count(hidden.mesh))
    {
        return false;
    }
    FVM_GraphicsMesh *unchanged = projected.mesh;
    world.values[0] = std::numeric_limits<float>::quiet_NaN();
    return fvm_graphics_mesh_project_device(local.mesh, &world, &camera, &host,
            &bounds, 0.25, FVM_GRAPHICS_MESH_MAX_PROJECT_WORK, &unchanged) == FVM_INVALID_ARGUMENT &&
        unchanged == projected.mesh;
}

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
/* EN: Reproduce a near-plane crossing with fractional fan edges. All strict
 * interior centers must be covered once, without a disagreement between
 * the top-left raster test and the texture interpolation (x86-64 regression).
 * RU: Воспроизвести пересечение near plane с дробными рёбрами веера.
 * Строго внутренние центры покрываются один раз, без расхождения
 * проверки top-left и интерполяции текстуры (регрессия x86-64). */
bool near_raster()
{
    const FVM_Scene3DCamera camera = {0, 0, 250};
    const FVM_Affine host = {1, 0, 0, 1, 0, 0};
    const FVM_PathBounds bounds = {0, 0, 320, 240};
    const FVM_Scene3DMatrix world = {{250, 200, 250, 0, 0, 1, 0, 0,
        0, 0, 1, 0, 20, 0, -250, 1}};
    const double xy[] = {-1, -20, 4, -20, -1, 20, 4, 20};
    const double uv[] = {0, 0, 1, 0, 0, 1, 1, 1};
    const long indices[] = {0, 1, 2, 1, 3, 2};
    Owner local, projected;
    unsigned char texel[] = {255, 136, 0, 128};
    FVM_RasterSurface source = {texel, 1, 1, 4};
    FVM_BitmapPaint paint;
    std::vector<unsigned char> data(320 * 240 * 4, 0);
    FVM_RasterSurface dst = {&data[0], 320, 240, 320 * 4};
    const FVM_RasterColor unused = {0, 0, 0, 0};
    if (fvm_bitmap_paint_init(&paint) != FVM_OK)
    {
        return false;
    }
    paint.source = &source;
    if (fvm_graphics_mesh_build(xy, 8, indices, 6, uv, 8,
            FVM_GRAPHICS_MESH_CULL_NONE, 10, &local.mesh) != FVM_OK ||
        fvm_graphics_mesh_project_device(local.mesh, &world, &camera, &host,
            &bounds, 1e-6, FVM_GRAPHICS_MESH_MAX_PROJECT_WORK, &projected.mesh) != FVM_OK ||
        fvm_graphics_mesh_draw(projected.mesh, &dst, unused, &paint,
            FVM_GRAPHICS_MESH_MAX_RASTER_WORK) != FVM_OK)
    {
        return false;
    }
    for (unsigned int y = 0; y < 240; ++y)
    {
        for (unsigned int x = 0; x < 320; ++x)
        {
            const double px = x + 0.5, py = y + 0.5;
            const double edge = std::fabs(py - 200) - (px - 250);
            const unsigned char *p = &data[y * dst.stride + x * 4];
            if (p[3] > 128 ||
                (px >= 255 && edge < -1e-8 && p[3] != 128) ||
                ((px < 255 || edge > 1e-8) && p[3] != 0))
            {
                std::fprintf(stderr, "near raster pixel (%u,%u): alpha %u, edge %.17g\n",
                    x, y, static_cast<unsigned>(p[3]), edge);
                return false;
            }
        }
    }
    return true;
}
#endif

}


/* EN: Run both independent numeric oracles.
 * RU: Выполнить оба независимых численных эталона. */
int main()
{
    if (!composition() || !near_plane())
    {
        std::fputs("projective mesh UV/UVT/near-plane test failed\n", stderr);
        return 1;
    }
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    if (!near_raster())
    {
        std::fputs("near-plane texture raster shared-edge test failed\n", stderr);
        return 1;
    }
#endif
    std::puts("Projective mesh UV/UVT composition, clipping, metadata and budget passed");
    return 0;
}
