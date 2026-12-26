/* Copyright (c) 2026 bhgv
 * EN: Independent device/local homography, horizon, invalid map and painted pixels.
 * RU: Независимая гомография устройство/локально, горизонт, ошибки и пиксели.
 */
#include "flashvm/projective_paint.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

namespace
{
const FVM_Scene3DCamera Camera = {0, 0, 100};
const FVM_Affine Host = {1.5, 0, 0, 1.25, 8, 7};
const FVM_Scene3DMatrix World = {{1, 0, 1, 0, 0, 1, 0, 0,
    0, 0, 1, 0, 0, 0, 0, 1}};


/* EN: At local (25,25), D=1.25, device=(38,32).
 * RU: В локальной (25,25) D=1,25, устройство=(38,32). */
bool numeric()
{
    FVM_ProjectivePaintMap map, unchanged;
    double x = 0, y = 0;
    if (fvm_projective_paint_map_prepare(&World, &Camera, &Host, 1e-6, &map) != FVM_OK ||
        fvm_projective_paint_map_sample(&map, 38, 32, &x, &y) != FVM_OK ||
        std::fabs(x - 25) > 1e-9 || std::fabs(y - 25) > 1e-9)
    {
        return false;
    }
    // EN: Beyond the horizon no local front point exists. / RU: За горизонтом нет видимой локальной точки.
    if (fvm_projective_paint_map_sample(&map, 200, 32, &x, &y) != FVM_NOT_FOUND ||
        std::fabs(x - 25) > 1e-9 || std::fabs(y - 25) > 1e-9)
    {
        return false;
    }
    unchanged = map;
    FVM_Scene3DMatrix collapsed = World;
    collapsed.values[5] = 0;
    if (fvm_projective_paint_map_prepare(&collapsed, &Camera, &Host, 1e-6, &unchanged) != FVM_NOT_FOUND ||
        std::memcmp(&map, &unchanged, sizeof(map)))
    {
        return false;
    }
    FVM_Affine bad = Host;
    bad.xx = std::numeric_limits<double>::quiet_NaN();
    if (fvm_projective_paint_map_prepare(&World, &Camera, &bad, 1e-6, &unchanged) != FVM_INVALID_ARGUMENT ||
        std::memcmp(&map, &unchanged, sizeof(map)))
    {
        return false;
    }
    FVM_ProjectivePaintMap near;
    return fvm_projective_paint_map_prepare(&World, &Camera, &Host, 2, &near) == FVM_OK &&
        fvm_projective_paint_map_sample(&near, 38, 32, &x, &y) == FVM_NOT_FOUND &&
        fvm_projective_paint_map_sample(&map, 38, 32, &x, &x) == FVM_INVALID_ARGUMENT;
}


/* EN: General mirrored/sheared view, nonzero projection center, both z and w
 * varying with local x/y. Independent forward equations test the adjugate.
 * RU: Общий отражённый/shear вид, ненулевой центр проекции, z и w зависят
 * от локальных x/y. Независимые прямые формулы проверяют дополнения. */
bool general_map()
{
    const FVM_Scene3DMatrix world = {{2, 1, 3, 0.125, -1, 2, 1, 0.25,
        0, 0, 1, 0, 11, 17, 21, 2}};
    const FVM_Scene3DCamera camera = {13, 9, 64};
    const FVM_Affine host = {-1.5, 0.25, 0.5, 1.25, 110, 30};
    FVM_ProjectivePaintMap map;
    if (fvm_projective_paint_map_prepare(&world, &camera, &host, 1e-6, &map) != FVM_OK)
    {
        return false;
    }
    for (unsigned i = 0; i < 10; ++i)
    {
        const double x = i * 0.75, y = 6 - i * 0.25;
        const double z = (3 * x + y + 21) / 64;
        const double d = 0.125 * x + 0.25 * y + 2 + z;
        const double sx = (2 * x - y + 11 + 13 * z) / d;
        const double sy = (x + 2 * y + 17 + 9 * z) / d;
        const double px = -1.5 * sx + 0.5 * sy + 110;
        const double py = 0.25 * sx + 1.25 * sy + 30;
        double lx, ly;
        if (fvm_projective_paint_map_sample(&map, px, py, &lx, &ly) != FVM_OK ||
            std::fabs(lx - x) > 1e-8 || std::fabs(ly - y) > 1e-8)
        {
            return false;
        }
    }
    return true;
}


#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
/* EN: A projected path remains reusable with different local paints and integer
 * tile origins. Verify quadrant, gradient and transparent hole independently.
 * RU: Проецируемый контур повторно используется с разными локальными заливками
 * и целыми началами плиток. Проверить квадрант, градиент и прозрачное отверстие. */
struct Path
{
    FVM_Path *path;
    Path() : path(0) {}
    ~Path() { fvm_path_destroy(path); }
};

bool rect(FVM_Path *p, double x0, double y0, double x1, double y1)
{
    const double x[] = {x0, x1, x1, x0}, y[] = {y0, y0, y1, y1};
    for (unsigned i = 0; i < 5; ++i)
    {
        FVM_PathCommand cmd = {};
        cmd.verb = !i ? FVM_PATH_MOVE : i == 4 ? FVM_PATH_CLOSE : FVM_PATH_LINE;
        if (i < 4)
        {
            cmd.x[0] = x[i];
            cmd.y[0] = y[i];
        }
        if (fvm_path_add(p, &cmd) != FVM_OK)
        {
            return false;
        }
    }
    return true;
}

bool render()
{
    const unsigned int width = 128, height = 128;
    const FVM_PathBounds bounds = {0, 0, width, height};
    const FVM_Affine shift = {1, 0, 0, 1, -8, -7};
    FVM_ProjectivePaintMap map, invalid;
    Path local, device, tile;
    if (fvm_projective_paint_map_prepare(&World, &Camera, &Host, 1e-6, &map) != FVM_OK ||
        fvm_path_create(&local.path) != FVM_OK || !rect(local.path, 0, 0, 80, 80) ||
        !rect(local.path, 8, 8, 16, 16) ||
        fvm_scene3d_project_fill_path_device(&World, &Camera, &Host, local.path, &bounds,
            1e-6, 0.125, FVM_SCENE3D_PROJECTED_PATH_MAX_WORK, &device.path) != FVM_OK ||
        fvm_path_create(&tile.path) != FVM_OK ||
        fvm_path_append(tile.path, device.path, &shift) != FVM_OK)
    {
        return false;
    }
    unsigned char rgba[] = {255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,0,255};
    FVM_RasterSurface tex = {rgba, 2, 2, 8};
    FVM_BitmapPaint bitmap;
    FVM_Gradient gradient;
    if (fvm_bitmap_paint_init(&bitmap) != FVM_OK || fvm_gradient_init(&gradient) != FVM_OK)
    {
        return false;
    }
    const FVM_Affine scale = {40, 0, 0, 40, 0, 0};
    bitmap.matrix = scale;
    bitmap.source = &tex;
    bitmap.repeat = 0;
    bitmap.smoothing = 0;
    const FVM_GradientStop stops[] = {{0, {255,0,0,255}}, {0.5, {255,0,0,255}},
        {0.5, {0,0,255,255}}, {1, {0,0,255,255}}};
    gradient.matrix = scale;
    gradient.matrix.x0 = 40;
    gradient.stops = stops;
    gradient.count = 4;
    std::vector<unsigned char> data(width * height * 4, 0), shifted(data.size(), 0);
    FVM_RasterSurface target = {&data[0], width, height, width * 4};
    FVM_RasterSurface tile_target = {&shifted[0], width, height, width * 4};
    // EN: The source point (25,25) has UV (0.625,0.625) in the 2-pixel bitmap matrix
    // and is red; hole center around (12,12) maps to (24,20).
    // RU: Точка (25,25) имеет UV (0,625;0,625) в матрице bitmap и красная;
    // центр отверстия около (12,12) даёт (24,20).
    if (fvm_path_draw_projective_bitmap(device.path, &target, &bitmap, &map, 0, 0, 1, 0) != FVM_OK ||
        fvm_path_draw_projective_bitmap(tile.path, &tile_target, &bitmap, &map, 8, 7, 1, 0) != FVM_OK ||
        data[(32 * width + 38) * 4] != 255 || data[(20 * width + 24) * 4 + 3] ||
        data[(24 * width + 59) * 4 + 1] != 255)
    {
        return false;
    }
    for (unsigned y = 7; y < height; ++y)
    {
        for (unsigned x = 8; x < width; ++x)
        {
            if (std::memcmp(&data[(y * width + x) * 4], &shifted[((y - 7) * width + x - 8) * 4], 4))
            {
                return false;
            }
        }
    }
    // EN: A malformed copied map must not publish pixels. / RU: Неверная копия карты не меняет пиксели.
    invalid = map;
    invalid.depth_scale = 0;
    const std::vector<unsigned char> before = data;
    if (fvm_path_draw_projective_bitmap(device.path, &target, &bitmap, &invalid, 0, 0, 1, 0) != FVM_INVALID_ARGUMENT ||
        before != data)
    {
        return false;
    }
    std::memset(&data[0], 0, data.size());
    std::memset(&shifted[0], 0, shifted.size());
    if (fvm_path_draw_projective_gradient(device.path, &target, &gradient, &map, 0, 0, 1,
            FVM_GRADIENT_SPREAD_PAD, FVM_GRADIENT_INTERPOLATION_RGB, 0, 0) != FVM_OK ||
        fvm_path_draw_projective_gradient(tile.path, &tile_target, &gradient, &map, 8, 7, 1,
            FVM_GRADIENT_SPREAD_PAD, FVM_GRADIENT_INTERPOLATION_RGB, 0, 0) != FVM_OK ||
        data[(32 * width + 38) * 4] != 255 || data[(24 * width + 59) * 4 + 2] != 255 ||
        data[(20 * width + 24) * 4 + 3])
    {
        return false;
    }
    for (unsigned y = 7; y < height; ++y)
    {
        for (unsigned x = 8; x < width; ++x)
        {
            if (std::memcmp(&data[(y * width + x) * 4], &shifted[((y - 7) * width + x - 8) * 4], 4))
            {
                return false;
            }
        }
    }
    return true;
}
#endif
}


int main()
{
    if (!numeric() || !general_map())
    {
        std::fputs("projective paint map oracle failed\n", stderr);
        return 1;
    }
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    if (!render())
    {
        std::fputs("projective paint pixel oracle failed\n", stderr);
        return 1;
    }
#endif
    std::puts("Projective paint inverse map passed");
    return 0;
}
