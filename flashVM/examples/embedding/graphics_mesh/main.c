/* Copyright (c) 2026 bhgv
 * EN: Inspect a two-triangle quad and sample a perspective UVT coordinate.
 * RU: Исследовать четырёхугольник из двух треугольников и выборку UVT.
 */
#include "flashvm/graphics_mesh.h"
#include <stdio.h>
#include <math.h>

int main(void)
{
    /* EN: Second triangle deliberately has the opposite winding.
     * RU: Второй треугольник намеренно имеет обратный обход. */
    const double xy[] = {0, 0, 10, 0, 0, 10, 10, 10};
    const long indices[] = {0, 1, 2, 1, 2, 3};
    const double uvt[] = {0, 0, 1, 1, 0, 2, 0, 1, 4, 1, 1, 2};
    FVM_GraphicsMesh *mesh = 0, *culled = 0;
    FVM_GraphicsMeshSample sample;
    FVM_GraphicsMeshTriangle triangle;
    FVM_Path *outline = 0;
    int a, b, status = 1;

    /* EN: Copy input, inspect source winding, and sample an interior point.
     * RU: Скопировать вход, проверить обход и выборку внутренней точки. */
    if (fvm_graphics_mesh_build(xy, 8, indices, 6, uvt, 12,
            FVM_GRAPHICS_MESH_CULL_NONE, 10, &mesh) != FVM_OK ||
        fvm_graphics_mesh_count(mesh) != 2 ||
        fvm_graphics_mesh_get(mesh, 1, &triangle) != FVM_OK ||
        triangle.area2 != -100 ||
        fvm_graphics_mesh_sample(mesh, 0, 2, 3, &sample) != FVM_OK ||
        !sample.inside || fabs(sample.u - 4.0 / 21) > 1e-10 ||
        fabs(sample.v - 12.0 / 21) > 1e-10 || fabs(sample.t - 2.1) > 1e-10)
    {
        goto done;
    }
    printf("triangles %lu\n", (unsigned long)fvm_graphics_mesh_count(mesh));
    printf("second area %.0f\n", triangle.area2);
    printf("uvt %.6f %.6f %.6f\n", sample.u, sample.v, sample.t);

    /* EN: Solid union normalizes winding; culling leaves only the
     * clockwise triangle when the negative orientation is removed.
     * RU: Объединение нормализует обход; после отсечения отрицательного
     * направления остаётся треугольник с положительным обходом. */
    if (fvm_graphics_mesh_outline(mesh, &outline) != FVM_OK ||
        fvm_path_hit_test(outline, 2, 2, 0, 0, &a) != FVM_OK ||
        fvm_path_hit_test(outline, 8, 8, 0, 0, &b) != FVM_OK ||
        !a || !b ||
        fvm_graphics_mesh_build(xy, 8, indices, 6, uvt, 12,
            FVM_GRAPHICS_MESH_CULL_NEGATIVE, 10, &culled) != FVM_OK ||
        fvm_graphics_mesh_count(culled) != 1)
    {
        goto done;
    }
    printf("union %d %d\n", a, b);
    printf("culled %lu\n", (unsigned long)fvm_graphics_mesh_count(culled));
    status = 0;

done:
    fvm_path_destroy(outline);
    fvm_graphics_mesh_destroy(culled);
    fvm_graphics_mesh_destroy(mesh);
    return status;
}
