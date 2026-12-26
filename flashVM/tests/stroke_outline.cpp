/* Copyright (c) 2026 bhgv
 * EN: Native stroke coverage, clipping, union, work and output ownership.
 * RU: Нативное покрытие обводок, отсечение, объединение, бюджет и владение.
 */
#include "flashvm/stroke_outline.h"
#include "flashvm/projective_paint.h"
#include "../src/render/quality_internal.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>

namespace
{
struct Path
{
    FVM_Path *path;
    Path() : path(0) {}
    ~Path() { fvm_path_destroy(path); }
};

void point(FVM_Path *p, FVM_PathVerb verb, double x = 0, double y = 0)
{
    FVM_PathCommand cmd = {};
    cmd.verb = verb;
    cmd.x[0] = x;
    cmd.y[0] = y;
    assert(fvm_path_add(p, &cmd) == FVM_OK);
}

bool hit(const FVM_Path *p, double x, double y)
{
    int result = 0;
    assert(fvm_path_hit_test(p, x, y, 0, 0, &result) == FVM_OK);
    return result != 0;
}

bool reference(const FVM_Path *p, double x, double y, unsigned start, unsigned end, unsigned join, double miter)
{
    int result = 0;
    assert(fvm_path_hit_test_style(p, x, y, 8, 0, &result, FVM_StrokeCaps(start, end), join, miter) == FVM_OK);
    return result != 0;
}

/* EN: Compare against the existing independent stroke point query away from
 * approximation boundaries. Cover mixed caps, closed contours, reversal,
 * overlaps and clipped miter limit in one centerline.
 * RU: Сравнить с независимым hit-тестом обводок вдали от границ допуска.
 * Проверить разные торцы, замыкание, разворот, наложения и срез miter. */
void straight()
{
    Path center;
    assert(fvm_path_create(&center.path) == FVM_OK);
    point(center.path, FVM_PATH_MOVE, 10, 10);
    point(center.path, FVM_PATH_LINE, 30, 10);
    point(center.path, FVM_PATH_LINE, 30, 26);
    point(center.path, FVM_PATH_LINE, 42, 18);
    point(center.path, FVM_PATH_LINE, 30, 26);
    point(center.path, FVM_PATH_MOVE, 12, 35);
    point(center.path, FVM_PATH_LINE, 29, 35);
    point(center.path, FVM_PATH_LINE, 29, 48);
    point(center.path, FVM_PATH_LINE, 12, 48);
    point(center.path, FVM_PATH_CLOSE);
    point(center.path, FVM_PATH_MOVE, 18, 30); // isolated point / одиночная точка
    for (unsigned start = 0; start < 3; ++start)
    {
        for (unsigned end = 0; end < 3; ++end)
        {
            for (unsigned join = 0; join < 3; ++join)
            {
                Path outline;
                assert(fvm_path_stroke_outline(center.path, 8, start, end, join, 1.25, 0.01,
                    FVM_PATH_STROKE_OUTLINE_MAX_WORK, &outline.path) == FVM_OK);
                unsigned checked = 0;
                for (unsigned iy = 0; iy < 56; ++iy)
                {
                    for (unsigned ix = 0; ix < 52; ++ix)
                    {
                        const double x = ix + 0.37, y = iy + 0.61;
                        const bool expected = reference(center.path, x, y, start, end, join, 1.25);
                        bool stable = true;
                        for (int dy = -1; dy <= 1; dy += 2)
                        {
                            for (int dx = -1; dx <= 1; dx += 2)
                            {
                                stable = stable && reference(center.path, x + dx * 0.04, y + dy * 0.04,
                                    start, end, join, 1.25) == expected;
                            }
                        }
                        if (stable)
                        {
                            if (hit(outline.path, x, y) != expected)
                            {
                                std::fprintf(stderr, "cap=%u,%u join=%u point=%.2f,%.2f expected=%d\n",
                                    start, end, join, x, y, expected);
                                assert(false);
                            }
                            ++checked;
                        }
                    }
                }
                assert(checked > 2600);
                assert(!hit(outline.path, 20, 42)); // hollow interior / пустая середина
            }
        }
    }
    FVM_Path *unchanged = center.path;
    assert(fvm_path_stroke_outline(center.path, 8, 0, 0, 0, 3, 0.01, 1, &unchanged) == FVM_UNSUPPORTED);
    assert(unchanged == center.path);
    assert(fvm_path_stroke_outline(center.path, 8, 9, 0, 0, 3, 0.01, 100, &unchanged) == FVM_INVALID_ARGUMENT);
    assert(unchanged == center.path);
    assert(fvm_path_count(center.path) == 11);
}

/* EN: Curved path with a collinear reversal followed by a quadratic arch.
 * RU: Кривая с коллинеарным возвратом и следующей квадратичной дугой. */
void curves()
{
    Path center, outline;
    assert(fvm_path_create(&center.path) == FVM_OK);
    point(center.path, FVM_PATH_MOVE, 10, 20);
    FVM_PathCommand cmd = {};
    cmd.verb = FVM_PATH_CUBIC;
    cmd.x[0] = 45; cmd.y[0] = 20;
    cmd.x[1] = 45; cmd.y[1] = 20;
    cmd.x[2] = 10; cmd.y[2] = 20;
    assert(fvm_path_add(center.path, &cmd) == FVM_OK);
    point(center.path, FVM_PATH_MOVE, 10, 50);
    cmd.verb = FVM_PATH_QUADRATIC;
    cmd.x[0] = 30; cmd.y[0] = 10;
    cmd.x[1] = 50; cmd.y[1] = 50;
    assert(fvm_path_add(center.path, &cmd) == FVM_OK);
    assert(fvm_path_stroke_outline(center.path, 6, 0, 0, 0, 3, 0.01,
        FVM_PATH_STROKE_OUTLINE_MAX_WORK, &outline.path) == FVM_OK);
    assert(hit(outline.path, 35, 20));
    assert(!hit(outline.path, 42, 20));
    assert(hit(outline.path, 30, 30));
    assert(!hit(outline.path, 30, 40));
}

/* EN: Use a clipped perspective transform where the horizon is crossed.
 * Compare projected coverage against the inverse point on the visible plane.
 * RU: Перспективное преобразование с пересечением горизонта и отсечением.
 * Сопоставить покрытие с обратной точкой в видимой плоскости. */
void perspective()
{
    const FVM_Scene3DMatrix world = {{1, 0, 1, 0, 0, 1, 0, 0,
        0, 0, 1, 0, 0, 0, 0, 1}};
    const FVM_Scene3DCamera camera = {0, 0, 40};
    const FVM_Affine device = {1, 0, 0, 1, 40, 30};
    const FVM_PathBounds viewport = {0, 0, 96, 68};
    Path center, outline, projected;
    assert(fvm_path_create(&center.path) == FVM_OK);
    point(center.path, FVM_PATH_MOVE, -60, 0);
    point(center.path, FVM_PATH_LINE, 60, 0);
    assert(fvm_path_stroke_outline(center.path, 8, 1, 2, 0, 3, 0.01,
        FVM_PATH_STROKE_OUTLINE_MAX_WORK, &outline.path) == FVM_OK);
    assert(fvm_scene3d_project_fill_path_device(&world, &camera, &device, outline.path,
        &viewport, 1e-6, 0.125, FVM_SCENE3D_PROJECTED_PATH_MAX_WORK, &projected.path) == FVM_OK);
    FVM_ProjectivePaintMap map;
    assert(fvm_projective_paint_map_prepare(&world, &camera, &device, 1e-6, &map) == FVM_OK);
    unsigned covered = 0;
    for (int y = 0; y < 68; ++y)
    {
        for (int x = 0; x < 96; ++x)
        {
            double lx, ly;
            const bool visible = fvm_projective_paint_map_sample(&map, x + 0.5, y + 0.5, &lx, &ly) == FVM_OK;
            const bool expected = visible && lx >= -60 && lx <= 64 && std::fabs(ly) <= 4;
            assert(hit(projected.path, x + 0.5, y + 0.5) == expected);
            covered += expected ? 1 : 0;
        }
    }
    assert(covered > 400);
}
}

int main()
{
    straight();
    curves();
    perspective();
    std::puts("stroke outline: cap/join, curves, clipped projection and budget passed");
    return 0;
}
