/* Copyright (c) 2026 bhgv
 * [GC:] EN: Duplicate a retained script bitmap stroke and then clear the source.
 * RU: Дублировать сохраняемую скриптовую bitmap-обводку и очистить источник.
 */
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "../src/standard/bitmap_fill.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include <cstdio>

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Call a geometry method with two coordinates.
 * RU: Вызвать метод геометрии с двумя координатами. */
bool point(FVM_Context *context, FVM_Object *clip, const char *name, double x, double y)
{
    const FVM_Value args[] = {number(x), number(y)};
    FVM_Value out;
    return fvm_object_call(context, clip, name, 2, args, &out) == FVM_OK;
}


/* [GC:] EN: Verify that duplicate shares only the immutable bitmap paint,
 * not editable current paths, and retains the source after clear and collection.
 * RU: Проверить общую неизменяемую bitmap-обводку, независимые редактируемые
 * пути дубликата и сохранение источника после clear и сборки. */
bool exercise(FVM_Context *context)
{
    FVM_Object *root = 0, *image = 0;
    FVM_Value child_args[2], clip, result, hint, image_args[4];
    fvm_value_string(child_args, "source");
    child_args[1] = number(1);
    image_args[0] = number(2);
    image_args[1] = number(2);
    fvm_value_boolean(image_args + 2, false);
    image_args[3] = number(0x00112233);
    if (fvm_standard_install(context) != FVM_OK ||
        fvm_movieclip_create(context, "root", 1, &root) != FVM_OK ||
        fvm_gc_pin(context, root) != FVM_OK ||
        fvm_object_call(context, root, "createEmptyMovieClip", 2, child_args, &clip) != FVM_OK ||
        clip.type != FVM_VALUE_OBJECT ||
        fvm_construct(context, "flash.display.BitmapData", 4, image_args, &image) != FVM_OK ||
        fvm_gc_pin(context, image) != FVM_OK)
    {
        return false;
    }
    FVM_Value line[7];
    line[0] = number(8);
    line[1] = number(0);
    line[2] = number(100);
    fvm_value_boolean(line + 3, true);
    fvm_value_string(line + 4, "none");
    fvm_value_string(line + 5, "square");
    fvm_value_string(line + 6, "bevel");
    FVM_Object *data = 0, *pen = 0, *active = 0;
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    if (state(clip.object, data) != FVM_OK ||
        fvm_object_call(context, clip.object, "lineStyle", 7, line, &result) != FVM_OK ||
        fvm_movieclip_bitmap_style(context, data, image, identity, true, false, true) != FVM_OK ||
        !point(context, clip.object, "moveTo", 10, 10) ||
        !point(context, clip.object, "lineTo", 50, 10) ||
        private_object(data, "lineBitmap", pen) != FVM_OK ||
        private_object(data, "active", active) != FVM_OK)
    {
        return false;
    }
    fvm_value_string(child_args, "duplicate");
    child_args[1] = number(2);
    FVM_Value copy;
    FVM_Object *copied = 0, *copy_pen = 0, *copy_active = 0, *copy_path_paint = 0;
    if (fvm_object_call(context, clip.object, "duplicateMovieClip", 2, child_args, &copy) != FVM_OK ||
        copy.type != FVM_VALUE_OBJECT || state(copy.object, copied) != FVM_OK ||
        private_object(copied, "lineBitmap", copy_pen) != FVM_OK || copy_pen != pen ||
        private_object(copied, "active", copy_active) != FVM_OK || copy_active == active ||
        private_object(copy_active, "lineBitmap", copy_path_paint) != FVM_OK || copy_path_paint != pen ||
        field(copied, "linePixelHinting", hint) != FVM_OK || hint.type != FVM_VALUE_NUMBER || hint.number != 1)
    {
        return false;
    }
    // EN: Release source pen and explicit image pin. Only duplicate retains it.
    // RU: Освободить исходное перо и pin изображения; его держит дубликат.
    FVM_Object *retained_image = 0;
    return fvm_object_call(context, clip.object, "clear", 0, 0, &result) == FVM_OK &&
        data->properties.find("lineBitmap") == data->properties.end() &&
        fvm_gc_unpin(context, image) == FVM_OK && fvm_gc_collect(context, 0) == FVM_OK &&
        private_object(copy_pen, "source", retained_image) == FVM_OK && retained_image == image &&
        private_object(copy_active, "lineBitmap", copy_path_paint) == FVM_OK && copy_path_paint == pen;
}
}


/* EN: Run the native lifetime test in one isolated context.
 * RU: Выполнить нативный тест срока жизни в одном изолированном контексте. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    const bool ready = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK;
    const bool passed = ready && exercise(context);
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
        std::fputs("Script bitmap stroke duplicate/clear failed\n", stderr);
        return 1;
    }
    std::puts("Script bitmap stroke: duplicate, independent path and GC lifetime passed");
    return 0;
}
