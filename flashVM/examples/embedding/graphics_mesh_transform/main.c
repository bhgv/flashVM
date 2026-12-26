/* Copyright (c) 2026 bhgv
 * EN: Reflect a bounded UV mesh without reapplying local culling.
 * RU: Отразить ограниченный UV mesh без повторного локального culling.
 */
#include "flashvm/graphics_mesh.h"
#include <stdio.h>

int main(void)
{
    const double xy[] = {0, 0, 4, 0, 0, 4};
    const double uv[] = {0, 0, 1, 0, 0, 1};
    const FVM_Affine mirror = {-1, 0, 0, 1, 6, 1};
    FVM_GraphicsMesh *local = 0, *device = 0;
    FVM_GraphicsMeshTriangle triangle;
    FVM_GraphicsMeshSample sample;
    int status = 1;

    /* EN: Select the original clockwise triangle; mirror only after culling.
     * RU: Выбрать исходный треугольник по часовой; затем отразить. */
    if (fvm_graphics_mesh_build(xy, 6, 0, 0, uv, 6,
            FVM_GRAPHICS_MESH_CULL_NEGATIVE, 10, &local) != FVM_OK ||
        fvm_graphics_mesh_copy_affine(local, &mirror, &device) != FVM_OK ||
        fvm_graphics_mesh_get(device, 0, &triangle) != FVM_OK ||
        triangle.area2 != -16 || triangle.vertices[1].index != 1 ||
        fvm_graphics_mesh_sample(device, 0, 5, 2, &sample) != FVM_OK ||
        !sample.inside || sample.u != 0.25 || sample.v != 0.25)
    {
        goto done;
    }
    printf("mirrored area %.0f\n", triangle.area2);
    printf("sample %.2f %.2f\n", sample.u, sample.v);
    status = 0;

done:
    fvm_graphics_mesh_destroy(device);
    fvm_graphics_mesh_destroy(local);
    return status;
}
