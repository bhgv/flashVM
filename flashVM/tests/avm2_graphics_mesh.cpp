/* Copyright (c) 2026 bhgv
 * EN: Indexed/non-indexed triangles, culling, UVT, and failure atomicity.
 * RU: Индексированные/последовательные треугольники, culling, UVT и атомарность.
 */
#include "flashvm/graphics_mesh.h"
#include <cstdio>
#include <cmath>
#include <limits>

namespace
{
bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "graphics mesh: %s\n", description);
    }
    return good;
}

bool near(double a, double b)
{
    return std::fabs(a - b) <= 1e-10;
}

bool hit(const FVM_Path *path, double x, double y, int expected)
{
    int flag = -1;
    return fvm_path_hit_test(path, x, y, 0, 0, &flag) == FVM_OK && flag == expected;
}


/* EN: Independent analytic oracle for a right triangle with nonuniform T.
 * RU: Независимый аналитический эталон прямоугольного треугольника с разными T. */
bool oracle(const FVM_GraphicsMesh *mesh, size_t triangle, bool reverse)
{
    unsigned int tested = 0;
    for (int y = -1; y <= 11; ++y)
    {
        for (int x = -1; x <= 11; ++x)
        {
            FVM_GraphicsMeshSample sample;
            const bool inside = x >= 0 && y >= 0 && x + y <= 10;
            if (fvm_graphics_mesh_sample(mesh, triangle, x, y, &sample) != FVM_OK ||
                (sample.inside != 0) != inside)
            {
                return false;
            }
            if (inside)
            {
                const double a = 1 - (x + y) / 10.0, b = x / 10.0, c = y / 10.0;
                const double t = a + 2 * b + 4 * c;
                if (!near(sample.weights[0], a) || !near(sample.weights[reverse ? 2 : 1], b) ||
                    !near(sample.weights[reverse ? 1 : 2], c) ||
                    !near(sample.t, t) || !near(sample.u, 2 * b / t) || !near(sample.v, 4 * c / t))
                {
                    return false;
                }
            }
            ++tested;
        }
    }
    std::printf("oracle %u points, reverse %d\n", tested, reverse ? 1 : 0);
    return true;
}
}


int main()
{
    double xy[] = {0, 0, 10, 0, 0, 10, 10, 10};
    double uvt[] = {0, 0, 1, 1, 0, 2, 0, 1, 4, 1, 1, 2};
    const double uv[] = {0, 0, 1, 0, 0, 1, 1, 1};
    const long indices[] = {0, 1, 2, 0, 2, 1, 1, 3, 2, 1, 1, 1};
    const long bad[] = {0, 1, 4}, negative[] = {0, 1, -1}, dummy = 0;
    FVM_GraphicsMesh *mesh = 0, *positive = 0, *negative_cull = 0, *affine = 0, *empty = 0;
    FVM_Path *outline = 0;
    bool ok = check(fvm_graphics_mesh_build(xy, 8, indices, 12, uvt, 12,
        FVM_GRAPHICS_MESH_CULL_NONE, 10, &mesh) == FVM_OK &&
        fvm_graphics_mesh_count(mesh) == 3, "degenerate skipped");
    FVM_GraphicsMeshTriangle a, b;
    ok = ok && check(fvm_graphics_mesh_get(mesh, 0, &a) == FVM_OK && a.area2 == 100 &&
        a.uv_components == 3 && a.vertices[1].index == 1 &&
        fvm_graphics_mesh_get(mesh, 1, &b) == FVM_OK && b.area2 == -100 &&
        b.source_triangle == 1 && b.vertices[1].index == 2, "original order");
    ok = ok && check(oracle(mesh, 0, false) && oracle(mesh, 1, true), "UVT oracle");
    ok = ok && check(fvm_graphics_mesh_build(xy, 8, indices, 12, uvt, 12,
        FVM_GRAPHICS_MESH_CULL_POSITIVE, 10, &positive) == FVM_OK &&
        fvm_graphics_mesh_count(positive) == 1 &&
        fvm_graphics_mesh_build(xy, 8, indices, 12, uvt, 12,
        FVM_GRAPHICS_MESH_CULL_NEGATIVE, 10, &negative_cull) == FVM_OK &&
        fvm_graphics_mesh_count(negative_cull) == 2, "culling");
    ok = ok && check(fvm_graphics_mesh_build(xy, 6, 0, 0, uv, 6,
        FVM_GRAPHICS_MESH_CULL_NONE, 10, &affine) == FVM_OK &&
        fvm_graphics_mesh_count(affine) == 1 &&
        fvm_graphics_mesh_build(xy, 8, &dummy, 0, 0, 0,
        FVM_GRAPHICS_MESH_CULL_NONE, 10, &empty) == FVM_OK &&
        fvm_graphics_mesh_count(empty) == 0, "implicit vs explicit empty");
    FVM_GraphicsMeshSample sample;
    ok = ok && check(fvm_graphics_mesh_sample(affine, 0, 2, 3, &sample) == FVM_OK &&
        sample.inside && near(sample.u, 0.2) && near(sample.v, 0.3) && near(sample.t, 1), "affine UV");
    ok = ok && check(fvm_graphics_mesh_outline(mesh, &outline) == FVM_OK && fvm_path_count(outline) == 12 &&
        hit(outline, 2, 2, 1) && hit(outline, 8, 8, 1) && hit(outline, 11, 11, 0),
        "positive winding solid union");
    FVM_GraphicsMesh *sentinel = mesh;
    ok = ok && check(fvm_graphics_mesh_build(xy, 8, indices, 12, uvt, 12, 0, 9, &sentinel) == FVM_UNSUPPORTED &&
        sentinel == mesh && fvm_graphics_mesh_build(xy, 8, bad, 3, uvt, 12, 1, 10, &sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == mesh && fvm_graphics_mesh_build(xy, 8, negative, 3, uvt, 12, 0, 10, &sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == mesh && fvm_graphics_mesh_build(xy, 8, 0, 0, 0, 0, 0, 10, &sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == mesh && fvm_graphics_mesh_build(xy, 8, indices, 12, uvt, 11, 0, 10, &sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == mesh, "version, indices, lengths and atomic result");
    xy[0] = std::numeric_limits<double>::quiet_NaN();
    uvt[2] = 0;
    ok = ok && check(fvm_graphics_mesh_build(xy, 8, indices, 12, 0, 0, 0, 10, &sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == mesh, "invalid coordinate");
    xy[0] = 9;
    ok = ok && check(fvm_graphics_mesh_build(xy, 8, indices, 12, uvt, 12, 0, 10, &sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == mesh && fvm_graphics_mesh_get(mesh, 0, &a) == FVM_OK && a.vertices[0].x == 0 &&
        a.vertices[0].t == 1, "invalid T and independent snapshot");
    sample.inside = 99;
    ok = ok && check(fvm_graphics_mesh_sample(mesh, 3, 0, 0, &sample) == FVM_INVALID_ARGUMENT &&
        sample.inside == 99, "sample failure preserves output");
    fvm_path_destroy(outline);
    fvm_graphics_mesh_destroy(empty);
    fvm_graphics_mesh_destroy(affine);
    fvm_graphics_mesh_destroy(negative_cull);
    fvm_graphics_mesh_destroy(positive);
    fvm_graphics_mesh_destroy(mesh);
    return ok ? 0 : 1;
}
