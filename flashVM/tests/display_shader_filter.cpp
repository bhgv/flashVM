/* Copyright (c) 2026 bhgv
 * EN: Native detached ShaderFilter raster layer, extent and cache regression.
 * RU: Регрессия независимого растрового слоя ShaderFilter, размеров и кэша.
 */
#include "../src/render/display_filter_pixels.hpp"
#include "../src/render/movie_raster.hpp"
#include "../src/render/movie_raster_cache.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
/* EN: Stop on a failed invariant. / RU: Завершить тест при нарушении условия. */
void expect(bool success, const char *description)
{
    if (!success)
    {
        std::fprintf(stderr, "display shader: %s\n", description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Create an original nearest-sample shader, optionally force opaque alpha.
 * RU: Создать оригинальный шейдер ближайшей выборки, при необходимости
 * принудительно установить полную альфу. */
FVM_DisplayFilter shader(bool alpha)
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, '_', 'O', 'u', 't', 'C', 'o', 'o', 'r', 'd', 0,
        FVM_PBJ_OP_PARAMETER, 2, 4, 1, 0, 15, 'o', 'u', 't', 0,
        FVM_PBJ_OP_TEXTURE, 7, 4, 's', 'r', 'c', 0,
        FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0, 0xf0, 0, 0, 0x10, 7
    };
    const unsigned char opaque[] = {FVM_PBJ_OP_LOAD, 1, 0, 0x10, 0x3f, 0x80, 0, 0};
    FVM_DisplayFilter filter;
    filter.kind = FVM_FILTER_SHADER;
    filter.shader_code.assign(code, code + sizeof(code));
    if (alpha)
    {
        for (size_t i = 0; i < sizeof(opaque); ++i)
        {
            filter.shader_code.push_back(opaque[i]);
        }
    }
    filter.shader_input.resize(2);
    filter.shader_coordinate = 0;
    filter.shader_source = 7;
    filter.shader_extensions.left = 1;
    filter.shader_extensions.right = 2;
    return filter;
}


/* EN: Check padding, growth, negative crop and rejection without publication.
 * RU: Проверить заполнение строк, рост, отрицательную обрезку и отказ без публикации. */
void layer()
{
    unsigned char pixels[44];
    std::memset(pixels, 0, sizeof(pixels));
    pixels[20] = pixels[21] = pixels[42] = pixels[43] = 77;
    pixels[8] = pixels[11] = 255;
    FVM_RasterSurface surface = {pixels, 5, 2, 22};
    FVM_DisplayFilter filter = shader(true);
    unsigned char original[44];
    std::memcpy(original, pixels, sizeof(pixels));
    expect(fvm_display_shader(surface, filter, 1) == FVM_OUT_OF_MEMORY &&
        !std::memcmp(original, pixels, sizeof(pixels)), "scratch refusal preserves surface");
    expect(fvm_display_shader(surface, filter, 1024) == FVM_OK &&
        pixels[3] == 0 && pixels[7] == 255 && pixels[8] == 255 && pixels[11] == 255 &&
        pixels[15] == 255 && pixels[19] == 255 && pixels[20] == 77 && pixels[43] == 77,
        "asymmetric extension expands isolated pixels and preserves padding");
    filter = shader(false);
    filter.shader_extensions.left = -1;
    filter.shader_extensions.right = -2;
    expect(fvm_display_shader(surface, filter, 1024) == FVM_OK &&
        !pixels[7] && pixels[8] == 255 && pixels[11] == 255 && !pixels[15] && !pixels[19],
        "negative extent clears cropped old pixels");
    filter.shader_extensions.left = -2;
    expect(fvm_display_shader(surface, filter, 1024) == FVM_OK && !pixels[11] &&
        pixels[20] == 77, "empty extent clears layer, not padding");
}


#if !defined(NO_GRAPHICS)
/* EN: Build a filled one-pixel rectangle at an explicit horizontal location.
 * RU: Создать прямоугольник в один пиксель с заданной горизонтальной координатой. */
FVM_Path *pixel_path(double x)
{
    FVM_Path *path = 0;
    expect(fvm_path_create(&path) == FVM_OK, "create rectangle");
    const double points[4][2] = {{x, 1}, {x + 1, 1}, {x + 1, 2}, {x, 2}};
    FVM_PathCommand command;
    std::memset(&command, 0, sizeof(command));
    for (unsigned int i = 0; i < 4; ++i)
    {
        command.verb = i ? FVM_PATH_LINE : FVM_PATH_MOVE;
        command.x[0] = points[i][0];
        command.y[0] = points[i][1];
        expect(fvm_path_add(path, &command) == FVM_OK, "add rectangle vertex");
    }
    command.verb = FVM_PATH_CLOSE;
    expect(fvm_path_add(path, &command) == FVM_OK, "close rectangle");
    return path;
}


/* EN: Replay an offscreen source with an extended visible filter and verify
 * cache reuse and invalidation on modified shader bytes.
 * RU: Воспроизвести источник за экраном с видимым расширенным фильтром,
 * проверить попадание кэша и инвалидирование при изменении PBJ. */
void recording()
{
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    const FVM_RasterColor red = {255, 0, 0, 255};
    FVM_Path *path = pixel_path(-1);
    FVM_RasterCache *cache = fvm_raster_cache_create(0);
    expect(cache != 0, "create raster cache");
    unsigned char pixels[4 * 3 * 4];
    FVM_RasterSurface surface = {pixels, 4, 3, 16};
    for (unsigned int pass = 0; pass < 3; ++pass)
    {
        FVM_MovieRaster *owner = fvm_movie_raster_create(4, 3, transparent);
        FVM_MovieRaster *group = 0;
        fvm_detail::vector<FVM_DisplayFilter> filters;
        filters.push_back(shader(pass != 2));
        expect(owner && fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, filters,
            &group, cache, false) == FVM_OK &&
            fvm_movie_raster_path(group, path, red, 0, 0, false) == FVM_OK &&
            fvm_movie_raster_draw(owner, &surface) == FVM_OK, "replay detached shader group");
        expect(pixels[19] == (pass == 2 ? 0 : 255) &&
            pixels[23] == (pass == 2 ? 0 : 255) && !pixels[27],
            "offscreen source expands into viewport, changed code invalidates cache");
        expect(fvm_raster_cache_hits(cache) == (pass ? 1UL : 0UL), "cache identity includes shader bytes");
        fvm_movie_raster_destroy(owner);
    }
    /* EN: A required oversized work plane must not silently use the viewport.
     * RU: Слишком большой обязательный слой не должен подменяться окном. */
    FVM_MovieRaster *owner = fvm_movie_raster_create(4, 3, transparent);
    FVM_MovieRaster *group = 0;
    fvm_detail::vector<FVM_DisplayFilter> oversized;
    FVM_DisplayFilter large = shader(true);
    large.shader_extensions.right = 5000;
    oversized.push_back(large);
    expect(owner && fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, oversized,
        &group, 0, false) == FVM_OK &&
        fvm_movie_raster_path(group, path, red, 0, 0, false) == FVM_OK &&
        fvm_movie_raster_draw(owner, &surface) == FVM_OUT_OF_MEMORY,
        "oversized required plane fails, no viewport fallback");
    fvm_movie_raster_destroy(owner);
    fvm_path_destroy(path);
    fvm_raster_cache_release(cache);
}
#endif
}


/* EN: Exercise both paths when a renderer is compiled.
 * RU: Проверить оба пути при наличии рендерера. */
int main()
{
    layer();
#if !defined(NO_GRAPHICS)
    recording();
#endif
    std::puts("Detached ShaderFilter: layer, crop, budget, offscreen and cache passed");
    return 0;
}
