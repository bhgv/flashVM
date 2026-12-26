/* Copyright (c) 2026 bhgv
 * EN: Project and sample a UVT triangle in a clipped device viewport.
 * RU: Проецировать и выбрать UVT треугольник в отсечённом viewport.
 */
#include "flashvm/graphics_mesh.h"
#include <math.h>
#include <stdio.h>

int main(void)
{
    const double xy[] = {0, 0, 100, 0, 0, 100};
    const double uvt[] = {0, 0, 1, 1, 0, 2, 0, 1, 1};
    const FVM_Scene3DMatrix world = {{1, 0, 1, 0, 0, 1, 0, 0,
        0, 0, 1, 0, 0, 0, 0, 1}};
    const FVM_Scene3DCamera camera = {0, 0, 100};
    const FVM_Affine host = {1.5, 0, 0, 1.25, 8, 7};
    const FVM_PathBounds viewport = {10, 10, 65, 75};
    FVM_GraphicsMesh *local = 0, *device = 0;
    FVM_GraphicsMeshSample sample;
    size_t i;
    int status = 1;

    /* EN: Build local UVT, then project once into a separate owned mesh.
     * RU: Создать локальный UVT, затем проецировать в отдельный собственный mesh. */
    if (fvm_graphics_mesh_build(xy, 6, 0, 0, uvt, 9,
            FVM_GRAPHICS_MESH_CULL_NONE, 10, &local) != FVM_OK ||
        fvm_graphics_mesh_project_device(local, &world, &camera, &host,
            &viewport, 1e-6, FVM_GRAPHICS_MESH_MAX_PROJECT_WORK, &device) != FVM_OK)
    {
        goto done;
    }
    /* EN: Local (25,25) -> stage (20,20) -> device (38,32).
     * RU: Локальная (25,25) -> сцена (20,20) -> устройство (38,32). */
    for (i = 0; i < fvm_graphics_mesh_count(device); ++i)
    {
        if (fvm_graphics_mesh_sample(device, i, 38, 32, &sample) != FVM_OK)
        {
            goto done;
        }
        if (sample.inside)
        {
            if (fabs(sample.u - 0.4) < 1e-8 && fabs(sample.v - 0.2) < 1e-8)
            {
                printf("projected UV %.2f %.2f\n", sample.u, sample.v);
                status = 0;
            }
            break;
        }
    }

done:
    fvm_graphics_mesh_destroy(device);
    fvm_graphics_mesh_destroy(local);
    return status;
}
