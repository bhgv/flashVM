/* Copyright (c) 2026 bhgv
 * EN: Make a detached native texture recording and release its author data.
 * RU: Создать независимую текстурную запись и освободить исходные данные.
 */
#include "../../../src/render/movie_raster.hpp"
#include <cstdio>
#include <cstring>

int main()
{
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    /* EN/RU: Graphics profile required. / Нужен графический профиль. */
    return 77;
#else
    const double xy[] = {0, 0, 4, 0, 0, 4, 4, 4};
    const long indices[] = {0, 1, 2, 1, 2, 3};
    const double uv[] = {0, 0, 1, 0, 0, 1, 1, 1};
    unsigned char texture[] = {255, 0, 0, 255, 0, 255, 0, 255};
    unsigned char pixels[4 * 4 * 4];
    FVM_RasterSurface source = {texture, 2, 1, 8};
    FVM_RasterSurface dst = {pixels, 4, 4, 16};
    const FVM_RasterColor background = {0, 0, 0, 0};
    FVM_BitmapPaint style;
    FVM_GraphicsMesh *mesh = 0;
    FVM_MovieRaster *job = fvm_movie_raster_create(4, 4, background);
    int status = 1;

    fvm_bitmap_paint_init(&style);
    style.source = &source;
    style.repeat = 0;
    if (!job || fvm_graphics_mesh_build(xy, 8, indices, 6, uv, 8,
        FVM_GRAPHICS_MESH_CULL_NONE, 10, &mesh) != FVM_OK ||
        fvm_movie_raster_mesh(job, mesh, background, &style, 32) != FVM_OK)
    {
        goto done;
    }

    /* EN: Once recorded, source texture and mesh are independent of replay.
     * RU: После записи исходная текстура и mesh не нужны для вывода. */
    fvm_graphics_mesh_destroy(mesh);
    mesh = 0;
    std::memset(texture, 0, sizeof(texture));
    if (fvm_movie_raster_draw(job, &dst) != FVM_OK)
    {
        goto done;
    }
    for (unsigned int y = 0; y < 4; ++y)
    {
        for (unsigned int x = 0; x < 4; ++x)
        {
            const unsigned char expected[] = {
                static_cast<unsigned char>(x < 2 ? 255 : 0),
                static_cast<unsigned char>(x < 2 ? 0 : 255), 0, 255
            };
            if (std::memcmp(pixels + y * dst.stride + x * 4, expected, 4))
            {
                goto done;
            }
        }
    }
    std::printf("detached red green after source release\n");
    status = 0;

done:
    fvm_graphics_mesh_destroy(mesh);
    fvm_movie_raster_destroy(job);
    return status;
#endif
}
