/* Copyright (c) 2026 bhgv
 * EN: Render an authored lossless bitmap and bitmap-filled shape under the SWF 9 AS3 profile.
 * RU: Отрисовать авторское изображение lossless и фигуру с bitmap-заливкой в профиле AS3 SWF 9.
 */
#define FVM_BITMAP_SWF_FIXTURE_ONLY
#include "swf_bitmap_fill.cpp"
#include "flashvm/swf.h"

namespace
{


/* EN: Add the AS3 file attribute ahead of the canonical authored graphics tags.
 * RU: Добавить атрибут AS3 перед обычными тегами авторской графики. */
Bytes as3_movie(bool missing_bitmap)
{
    Bytes tags, empty, attributes;
    attributes.resize(4);
    attributes[0] = 8; /* FileAttributes.ActionScript3. */
    tag(tags, 69, attributes);
    if (!missing_bitmap)
    {
        tag(tags, 20, lossless(5, 2, 1, bitmap_raw()));
    }
    tag(tags, 32, bitmap_shape(0x42));
    tag(tags, 26, place(2 | 4, 1, 9, 0, 0));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes image = movie(tags, 1);
    image[3] = 9;
    return image;
}


/* EN: Load the authored SWF through its ordinary playback entry and compare native pixels.
 * RU: Загрузить авторский SWF штатным способом и сравнить пиксели нативной сцены. */
bool play(FVM_Context *context)
{
    const Bytes valid = as3_movie(false), invalid = as3_movie(true);
    FVM_Object *root = 0;
    if (fvm_load_memory(context, valid.begin(), valid.size()) != FVM_OK ||
        fvm_standard_install(context) != FVM_OK ||
        fvm_swf_root(context, &root) != FVM_OK ||
        fvm_movieclip_advance(context, root, 1) != FVM_OK ||
        fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    bitmap_pixels(context, root, 0x42);
    return fvm_movieclip_load_swf(context, invalid.begin(), invalid.size(), "invalid", &root) == FVM_INVALID_ARGUMENT && !root;
}
}


/* EN: Validate authored bitmap pixels and a missing dictionary reference.
 * RU: Проверить пиксели авторского изображения и отсутствующий элемент словаря. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    bool passed = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK;
    if (passed)
    {
        passed = fvm_context_create(runtime, &context) == FVM_OK && play(context);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    if (!passed)
    {
        std::fprintf(stderr, "AVM2 authored bitmap playback failed\n");
    }
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
