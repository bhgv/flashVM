/* Copyright (c) 2026 bhgv
 * EN: Record a native filtered layer and replay its offscreen extension.
 * RU: Записать нативный слой с фильтром и вывести расширение за пределы окна.
 */
#include "../../../src/render/movie_raster.hpp"
#include <cstdio>

#if !defined(NO_GRAPHICS)
namespace
{
/* EN: Fill the private renderer descriptor with an original PBJ shader.
 * RU: Заполнить закрытое описание рендерера оригинальным PBJ-шейдером. */
FVM_DisplayFilter filter()
{
    const unsigned char code[] = {
        FVM_PBJ_OP_VERSION, 1, 0, 0, 0,
        FVM_PBJ_OP_PARAMETER, 1, 2, 0, 0, 12, '_', 'O', 'u', 't', 'C', 'o', 'o', 'r', 'd', 0,
        FVM_PBJ_OP_PARAMETER, 2, 4, 1, 0, 15, 'o', 'u', 't', 0,
        FVM_PBJ_OP_TEXTURE, 7, 4, 's', 'r', 'c', 0,
        FVM_PBJ_OP_SAMPLE_NEAREST, 1, 0, 0xf0, 0, 0, 0x10, 7,
        FVM_PBJ_OP_LOAD, 1, 0, 0x10, 0x3f, 0x80, 0, 0
    };
    FVM_DisplayFilter value;
    value.kind = FVM_FILTER_SHADER;
    value.shader_code.assign(code, code + sizeof(code));
    value.shader_input.resize(2);
    value.shader_coordinate = 0;
    value.shader_source = 7;
    value.shader_extensions.right = 2;
    return value;
}


/* EN: Add a one-pixel offscreen rectangle to an allocated path.
 * RU: Добавить прямоугольник в один пиксель вне окна в выделенный контур. */
FVM_Result rectangle(FVM_Path *path)
{
    const FVM_PathCommand commands[] = {
        {FVM_PATH_MOVE, {-1, 0, 0}, {0, 0, 0}},
        {FVM_PATH_LINE, {0, 0, 0}, {0, 0, 0}},
        {FVM_PATH_LINE, {0, 0, 0}, {1, 0, 0}},
        {FVM_PATH_LINE, {-1, 0, 0}, {1, 0, 0}},
        {FVM_PATH_CLOSE, {0, 0, 0}, {0, 0, 0}}
    };
    for (size_t i = 0; i < sizeof(commands) / sizeof(*commands); ++i)
    {
        const FVM_Result status = fvm_path_add(path, &commands[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}
}
#endif


/* EN: Create, draw and destroy a detached native recording.
 * RU: Создать, нарисовать и освободить независимую нативную запись. */
int main()
{
#if defined(NO_GRAPHICS)
    std::puts("Requires an AGG or Cairo raster backend");
    return 77;
#else
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    const FVM_RasterColor red = {255, 0, 0, 255};
    FVM_MovieRaster *owner = fvm_movie_raster_create(4, 1, transparent);
    FVM_MovieRaster *group = 0;
    FVM_Path *path = 0;
    unsigned char pixels[16];
    FVM_RasterSurface target = {pixels, 4, 1, 16};
    fvm_detail::vector<FVM_DisplayFilter> effects;
    effects.push_back(filter());
    FVM_Result status = owner ? fvm_path_create(&path) : FVM_OUT_OF_MEMORY;
    if (status == FVM_OK)
    {
        status = rectangle(path);
    }
    if (status == FVM_OK)
    {
        status = fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, effects, &group, 0, false);
    }
    if (status == FVM_OK)
    {
        status = fvm_movie_raster_path(group, path, red, 0, 0, false);
    }
    if (status == FVM_OK)
    {
        status = fvm_movie_raster_draw(owner, &target);
    }
    fvm_path_destroy(path);
    fvm_movie_raster_destroy(owner);
    if (status != FVM_OK)
    {
        return 1;
    }
    for (size_t i = 0; i < sizeof(pixels); i += 4)
    {
        std::printf("%u %u %u %u\n", (unsigned int)pixels[i], (unsigned int)pixels[i + 1],
            (unsigned int)pixels[i + 2], (unsigned int)pixels[i + 3]);
    }
    return 0;
#endif
}
