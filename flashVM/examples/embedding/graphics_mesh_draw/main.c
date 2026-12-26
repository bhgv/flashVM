/* Copyright (c) 2026 bhgv
 * EN: Draw a textured quad through the shared device-space C API.
 * RU: Нарисовать текстурный четырёхугольник через общий C API устройства.
 */
#include "flashvm/graphics_mesh.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    /* EN/RU: Graphics profile required. / Нужен графический профиль. */
    return 77;
#else
    /* EN: Two opposite-winding triangles with shared diagonal.
     * RU: Два треугольника противоположного обхода с общей диагональю. */
    const double xy[] = {0, 0, 4, 0, 0, 4, 4, 4};
    const long indices[] = {0, 1, 2, 1, 2, 3};
    const double uv[] = {0, 0, 1, 0, 0, 1, 1, 1};
    unsigned char texels[] = {
        255, 0, 0, 255, 0, 255, 0, 255,
        0, 0, 255, 255, 255, 255, 0, 255
    };
    unsigned char pixels[4 * 4 * 4], before[sizeof(pixels)];
    FVM_RasterSurface src, dst;
    FVM_RasterColor unused = {0, 0, 0, 0};
    FVM_BitmapPaint paint;
    FVM_GraphicsMesh *mesh = 0;
    unsigned int x, y;
    int status = 1;

    src.pixels = texels;
    src.width = 2;
    src.height = 2;
    src.stride = 8;
    dst.pixels = pixels;
    dst.width = 4;
    dst.height = 4;
    dst.stride = 16;
    memset(pixels, 0, sizeof(pixels));
    if (fvm_bitmap_paint_init(&paint) != FVM_OK)
    {
        return 1;
    }
    paint.source = &src;
    paint.repeat = 0;
    if (fvm_graphics_mesh_build(xy, 8, indices, 6, uv, 8,
            FVM_GRAPHICS_MESH_CULL_NONE, 10, &mesh) != FVM_OK ||
        fvm_graphics_mesh_draw(mesh, &dst, unused, &paint, 32) != FVM_OK)
    {
        goto done;
    }

    /* EN: Each 2x2 destination quadrant must match a source texel.
     * RU: Каждый квадрант 2x2 должен совпадать с текселем источника. */
    for (y = 0; y < 4; ++y)
    {
        for (x = 0; x < 4; ++x)
        {
            if (memcmp(pixels + y * dst.stride + x * 4,
                    texels + ((y / 2) * 2 + x / 2) * 4, 4) != 0)
            {
                goto done;
            }
        }
    }
    printf("quad red green blue yellow\n");

    /* EN: Each bounding box contributes 16 candidate pixels.
     * RU: Каждый bounding box даёт 16 проверяемых пикселей. */
    memcpy(before, pixels, sizeof(pixels));
    if (fvm_graphics_mesh_draw(mesh, &dst, unused, &paint, 31) != FVM_ERROR ||
        memcmp(before, pixels, sizeof(pixels)) != 0)
    {
        goto done;
    }
    printf("budget 31 preserves 16 pixels\n");
    status = 0;

done:
    fvm_graphics_mesh_destroy(mesh);
    return status;
#endif
}
