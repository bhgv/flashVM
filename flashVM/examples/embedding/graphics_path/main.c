/* Copyright (c) 2026 bhgv
 * EN: Decode two contours, copy them into retained clips and compare winding.
 * RU: Декодировать два контура, копировать их в клипы и сравнить правила заливки.
 */
#include "flashvm/graphics_path.h"
#include "flashvm/movieclip.h"
#include "flashvm/scene3d.h"
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include <stdio.h>


/* EN: Set the ordinary retained fill without ActionScript execution.
 * RU: Установить обычную сохраняемую заливку без исполнения ActionScript. */
static int fill(FVM_Context *context, FVM_Object *clip)
{
    FVM_Value arg, out;
    fvm_value_number(&arg, 0x224466);
    return fvm_object_call(context, clip, "beginFill", 1, &arg, &out) == FVM_OK;
}


/* EN: Query precise geometry using the same API as AS3.
 * RU: Проверить точную геометрию общим с AS3 API. */
static int hit(FVM_Context *context, FVM_Object *clip, double x, double y, int expected)
{
    int found = -1;
    return fvm_scene3d_clip_hit_shape(context, clip, x, y, &found) == FVM_OK && found == expected;
}


int main(void)
{
    const long commands[] = {1, 2, 2, 2, 2, 1, 2, 2, 2, 2};
    const double coordinates[] = {0, 0, 100, 0, 100, 100, 0, 100, 0, 0,
        25, 25, 75, 25, 75, 75, 25, 75, 25, 25};
    const long invalid[] = {1, 2, 99};
    const double tail[] = {200, 200, 250, 250};
    const long cubic_commands[] = {1, 6, 2};
    const double cubic_coordinates[] = {0, 0, 0, 80, 80, 80, 80, 0, 0, 0};
    FVM_Value args[6], out;
    size_t i;
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    FVM_Object *even = 0, *nonzero = 0;
    FVM_Path *path = 0;
    int status = 1;

    /* EN: Numeric decode owns independent storage; no VM needed yet.
     * RU: Численное декодирование создаёт свой путь; VM пока не нужна. */
    if (fvm_graphics_path_build(commands, 10, coordinates, 20, 0, 0, 10, &path) != FVM_OK ||
        fvm_path_count(path) != 10)
    {
        goto done;
    }
    printf("commands %lu\n", (unsigned long)fvm_path_count(path));

    /* EN: Install the ordinary drawing API and keep both managed clips rooted.
     * RU: Установить обычный API рисования и удерживать оба клипа корнями. */
    if (fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK ||
        fvm_context_create(runtime, &foreign) != FVM_OK ||
        fvm_standard_install(context) != FVM_OK ||
        fvm_movieclip_create(context, "even", 1, &even) != FVM_OK ||
        fvm_gc_pin(context, even) != FVM_OK ||
        fvm_movieclip_create(context, "nonzero", 2, &nonzero) != FVM_OK ||
        fvm_gc_pin(context, nonzero) != FVM_OK ||
        !fill(context, even) || !fill(context, nonzero) ||
        fvm_graphics_clip_append_path(context, even, path, FVM_GRAPHICS_PATH_EVEN_ODD) != FVM_OK ||
        fvm_graphics_clip_draw_path(context, nonzero, commands, 10, coordinates, 20,
            FVM_GRAPHICS_PATH_NONZERO, 10) != FVM_OK)
    {
        goto done;
    }
    /* EN: No retained references to the original numeric path.
     * RU: В клипе нет заимствованных ссылок на исходный численный путь. */
    fvm_path_destroy(path);
    path = 0;
    if (fvm_gc_collect(context, 0) != FVM_OK ||
        !hit(context, even, 10, 10, 1) || !hit(context, even, 50, 50, 0) ||
        !hit(context, nonzero, 10, 10, 1) || !hit(context, nonzero, 50, 50, 1))
    {
        goto done;
    }
    puts("evenOdd 1 0");
    puts("nonZero 1 1");

    /* EN: Neither malformed input nor a foreign owner may change the clip.
     * RU: Некорректный вход и чужой владелец не меняют клип. */
    if (fvm_graphics_clip_draw_path(context, even, invalid, 3, tail, 4,
            FVM_GRAPHICS_PATH_EVEN_ODD, 10) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_clip_draw_path(foreign, even, commands, 10, coordinates, 20,
            FVM_GRAPHICS_PATH_NONZERO, 10) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_clip_draw_path(context, even, 0, 0, 0, 0,
            FVM_GRAPHICS_PATH_NONZERO, 10) != FVM_OK ||
        fvm_gc_collect(context, 0) != FVM_OK ||
        !hit(context, even, 50, 50, 0) || !hit(context, even, 220, 220, 0))
    {
        goto done;
    }
    puts("preserved 1");

    /* EN: Exercise both native cubic entry points without admitting SWF 13.
     * RU: Проверить обе нативные точки входа кубики без допуска SWF 13. */
    if (fvm_object_call(context, even, "clear", 0, 0, &out) != FVM_OK ||
        fvm_object_call(context, nonzero, "clear", 0, 0, &out) != FVM_OK ||
        !fill(context, even) || !fill(context, nonzero) ||
        fvm_graphics_clip_draw_path(context, even, cubic_commands, 3, cubic_coordinates, 10,
            FVM_GRAPHICS_PATH_EVEN_ODD, 13) != FVM_OK)
    {
        goto done;
    }
    fvm_value_number(args, 0);
    fvm_value_number(args + 1, 0);
    if (fvm_object_call(context, nonzero, "moveTo", 2, args, &out) != FVM_OK)
    {
        goto done;
    }
    for (i = 0; i < 6; ++i)
    {
        fvm_value_number(args + i, cubic_coordinates[i + 2]);
    }
    if (fvm_object_call(context, nonzero, "cubicCurveTo", 6, args, &out) != FVM_OK)
    {
        goto done;
    }
    fvm_value_number(args, 0);
    fvm_value_number(args + 1, 0);
    if (fvm_object_call(context, nonzero, "lineTo", 2, args, &out) != FVM_OK ||
        fvm_gc_collect(context, 0) != FVM_OK ||
        !hit(context, even, 40, 40, 1) || !hit(context, even, 40, 70, 0) ||
        !hit(context, nonzero, 40, 40, 1) || !hit(context, nonzero, 40, 70, 0))
    {
        goto done;
    }
    puts("cubic 1 0 1 0");
    status = 0;

done:
    fvm_path_destroy(path);
    if (foreign)
    {
        fvm_context_destroy(foreign);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return status;
}
