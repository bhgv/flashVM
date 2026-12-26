/* Copyright (c) 2026 bhgv
 * EN: Analytic triangle pixels, shared edges, UVT, aliasing and atomic work cap.
 * RU: Эталонные пиксели треугольников, общие рёбра, UVT, alias и лимит работы.
 */
#include "flashvm/graphics_mesh.h"
#include <cstdio>
#include <cstring>

namespace
{
struct Owned
{
    FVM_GraphicsMesh *mesh;
    Owned() : mesh(0) {}
    ~Owned() { fvm_graphics_mesh_destroy(mesh); }
};

bool check(bool good, const char *description)
{
    if (!good)
    {
        std::fprintf(stderr, "mesh draw: %s\n", description);
    }
    return good;
}

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
bool rgba(const FVM_RasterSurface &s, unsigned int x, unsigned int y,
          unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    const unsigned char *p = s.pixels + y * s.stride + x * 4;
    return p[0] == r && p[1] == g && p[2] == b && p[3] == a;
}


/* EN: Independent square oracle including centers exactly on a shared edge.
 * RU: Независимый эталон квадрата, включая центры точно на общем ребре. */
bool solid()
{
    unsigned char pixels[8 * 40];
    std::memset(pixels, 0x7b, sizeof(pixels));
    FVM_RasterSurface dst = {pixels, 8, 8, 40};
    for (unsigned int y = 0; y < 8; ++y)
    {
        for (unsigned int x = 0; x < 8; ++x)
        {
            pixels[y * 40 + x * 4 + 3] = 0;
        }
    }
    const double xy[] = {1, 1, 7, 1, 1, 7, 7, 7};
    const long indices[] = {0, 1, 2, 1, 2, 3};
    Owned mesh;
    const FVM_RasterColor color = {42, 84, 126, 128};
    if (!check(fvm_graphics_mesh_build(xy, 8, indices, 6, 0, 0, 0, 10, &mesh.mesh) == FVM_OK &&
        fvm_graphics_mesh_draw(mesh.mesh, &dst, color, 0, 72) == FVM_OK, "solid draw"))
    {
        return false;
    }
    for (unsigned int y = 0; y < 8; ++y)
    {
        for (unsigned int x = 0; x < 8; ++x)
        {
            const bool inner = x >= 1 && x < 7 && y >= 1 && y < 7;
            if (!(inner ? rgba(dst,x,y,42,84,126,128) : rgba(dst,x,y,123,123,123,0)))
            {
                return check(false, "shared edge, outside and alpha");
            }
        }
        for (unsigned int x = 32; x < 40; ++x)
        {
            if (pixels[y * 40 + x] != 123)
            {
                return check(false, "row padding");
            }
        }
    }
    unsigned char before[sizeof(pixels)];
    std::memcpy(before, pixels, sizeof(pixels));
    if (!check(fvm_graphics_mesh_draw(mesh.mesh, &dst, color, 0, 71) == FVM_ERROR &&
        !std::memcmp(before, pixels, sizeof(pixels)), "work failure atomic"))
    {
        return false;
    }
    const long over[] = {0, 1, 2, 0, 1, 2};
    Owned overlap;
    std::memset(pixels, 0, sizeof(pixels));
    return check(fvm_graphics_mesh_build(xy, 8, over, 6, 0, 0, 0, 10, &overlap.mesh) == FVM_OK &&
        fvm_graphics_mesh_draw(overlap.mesh, &dst, color, 0, 72) == FVM_OK &&
        rgba(dst,2,2,42,84,126,192), "deliberate overlap composes twice");
}


/* EN: Texture quadrants, perspective correction and aliased source.
 * RU: Квадранты текстуры, перспективная коррекция и совпадающий источник. */
bool texture()
{
    unsigned char texels[] = {255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,0,255};
    FVM_RasterSurface source = {texels, 2, 2, 8};
    FVM_BitmapPaint paint;
    if (fvm_bitmap_paint_init(&paint) != FVM_OK)
    {
        return false;
    }
    paint.source = &source;
    paint.repeat = 0;
    const FVM_RasterColor unused = {0,0,0,0};
    unsigned char pixels[8 * 8 * 4];
    FVM_RasterSurface dst = {pixels, 8, 8, 32};
    const double xy[] = {0,0,4,0,0,4,4,4}, uv[] = {0,0,1,0,0,1,1,1};
    const long indices[] = {0,1,2,1,2,3};
    Owned mesh;
    std::memset(pixels, 0, sizeof(pixels));
    if (!check(fvm_graphics_mesh_build(xy, 8, indices, 6, uv, 8, 0, 10, &mesh.mesh) == FVM_OK &&
        fvm_graphics_mesh_draw(mesh.mesh, &dst, unused, &paint, 32) == FVM_OK, "texture draw"))
    {
        return false;
    }
    for (unsigned int y = 0; y < 8; ++y)
    {
        for (unsigned int x = 0; x < 8; ++x)
        {
            const unsigned char *expected = x < 4 && y < 4 ? texels + ((y / 2) * 2 + x / 2) * 4 : 0;
            if (expected ? std::memcmp(pixels + y * 32 + x * 4, expected, 4) != 0 :
                !rgba(dst,x,y,0,0,0,0))
            {
                return check(false, "affine UV quadrants and clipping");
            }
        }
    }
    const double tri[] = {0,0,8,0,0,8};
    const double uvt[] = {0,0,1,1,0,2,0,1,4};
    Owned perspective;
    std::memset(pixels, 0, sizeof(pixels));
    if (!check(fvm_graphics_mesh_build(tri, 6, 0, 0, uvt, 9, 0, 10, &perspective.mesh) == FVM_OK &&
        fvm_graphics_mesh_draw(perspective.mesh, &dst, unused, &paint, 64) == FVM_OK &&
        rgba(dst,1,2,0,0,255,255), "UVT chooses blue rather than affine red"))
    {
        return false;
    }
    const double small[] = {0,0,2,0,0,2,2,2}, flipped[] = {1,0,0,0,1,1,0,1};
    Owned alias;
    const unsigned char swapped[] = {0,255,0,255,255,0,0,255,255,255,0,255,0,0,255,255};
    return check(fvm_graphics_mesh_build(small, 8, indices, 6, flipped, 8, 0, 10, &alias.mesh) == FVM_OK &&
        fvm_graphics_mesh_draw(alias.mesh, &source, unused, &paint, 8) == FVM_OK &&
        !std::memcmp(texels, swapped, sizeof(swapped)), "aliased texture snapshot");
}


/* EN: Clip negative coordinates and check repeat, premultiplied filtering
 * and color transform against independent two-texel arithmetic.
 * RU: Отсечь отрицательные координаты и проверить repeat, фильтрацию
 * с премультипликацией и преобразование цвета по двум текселям. */
bool clipped_filter()
{
    unsigned char pixels[4 * 3 * 4];
    unsigned char texels[] = {200, 0, 0, 255, 0, 200, 0, 0};
    FVM_RasterSurface dst = {pixels, 4, 3, 16};
    FVM_RasterSurface source = {texels, 2, 1, 8};
    FVM_BitmapPaint paint;
    if (fvm_bitmap_paint_init(&paint) != FVM_OK)
    {
        return false;
    }
    paint.source = &source;
    paint.smoothing = 1;
    paint.repeat = 1;
    paint.multiply[0] = 0.5;
    paint.add[1] = 20;
    /* EN: Constant u=-0.5 means x=-1; linear repeat selects both texels.
     * RU: Постоянный u=-0.5 означает x=-1; repeat смешивает оба текселя. */
    const double xy[] = {-2, -2, 3, -2, -2, 3, 3, 3};
    const long indices[] = {0, 1, 2, 1, 2, 3};
    const double uv[] = {-0.5, 0.5, -0.5, 0.5, -0.5, 0.5, -0.5, 0.5};
    const FVM_RasterColor color = {0, 0, 0, 0};
    Owned mesh, no_uv;
    std::memset(pixels, 0, sizeof(pixels));
    if (!check(fvm_graphics_mesh_build(xy, 8, indices, 6, uv, 8,
        FVM_GRAPHICS_MESH_CULL_NONE, 10, &mesh.mesh) == FVM_OK &&
        fvm_graphics_mesh_draw(mesh.mesh, &dst, color, &paint, 18) == FVM_OK,
        "negative clipping, repeat and smoothing"))
    {
        return false;
    }
    for (unsigned int y = 0; y < 3; ++y)
    {
        for (unsigned int x = 0; x < 4; ++x)
        {
            if (!(x < 3 ? rgba(dst, x, y, 100, 20, 0, 128) :
                          rgba(dst, x, y, 0, 0, 0, 0)))
            {
                return check(false, "independent alpha-aware filter");
            }
        }
    }
    unsigned char before[sizeof(pixels)];
    std::memcpy(before, pixels, sizeof(pixels));
    if (!check(fvm_graphics_mesh_build(xy, 8, indices, 6, 0, 0,
        FVM_GRAPHICS_MESH_CULL_NONE, 10, &no_uv.mesh) == FVM_OK &&
        fvm_graphics_mesh_draw(no_uv.mesh, &dst, color, &paint, 18) == FVM_INVALID_ARGUMENT &&
        !std::memcmp(before, pixels, sizeof(pixels)), "missing UV preserves surface"))
    {
        return false;
    }
    paint.repeat = 2;
    return check(fvm_graphics_mesh_draw(mesh.mesh, &dst, color, &paint, 18) ==
        FVM_INVALID_ARGUMENT && !std::memcmp(before, pixels, sizeof(pixels)), "invalid style preserves surface");
}
#else
/* EN: No graphics: validate before the capability gate, preserve pixels.
 * RU: Без графики: проверка до отказа возможностей, сохранение пикселей. */
bool no_graphics()
{
    const double xy[] = {0, 0, 2, 0, 0, 2};
    unsigned char pixels[4 * 4], before[sizeof(pixels)];
    FVM_RasterSurface dst = {pixels, 2, 2, 8};
    FVM_RasterColor color = {255, 0, 0, 255};
    Owned mesh;
    std::memset(pixels, 0x7b, sizeof(pixels));
    std::memcpy(before, pixels, sizeof(pixels));
    return check(fvm_graphics_mesh_build(xy, 6, 0, 0, 0, 0,
        FVM_GRAPHICS_MESH_CULL_NONE, 10, &mesh.mesh) == FVM_OK &&
        fvm_graphics_mesh_draw(mesh.mesh, &dst, color, 0, 4) == FVM_UNSUPPORTED &&
        fvm_graphics_mesh_draw(mesh.mesh, &dst, color, 0, 3) == FVM_ERROR &&
        fvm_graphics_mesh_draw(mesh.mesh, &dst, color, 0, 0) == FVM_INVALID_ARGUMENT &&
        !std::memcmp(before, pixels, sizeof(pixels)), "no-graphics validation and failure atomicity");
}
#endif
}

int main()
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    return solid() && texture() && clipped_filter() ? 0 : 1;
#else
    return no_graphics() ? 0 : 1;
#endif
}
