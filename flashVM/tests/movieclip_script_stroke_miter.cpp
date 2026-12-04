/* Copyright (c) 2026 bhgv
 * EN: Verify clipped Flash 8 miter geometry, bounds, hits and retained coverage.
 * RU: Проверить отсечение углов Flash 8, границы, попадания и сохранение покрытия.
 */
#include "script_stroke_fixture.hpp"


/* EN: Report the contract that failed in this process.
 * RU: Сообщить о нарушенном контракте этого процесса. */
static void check(bool valid, const char *description)
{
    if (!valid)
    {
        fprintf(stderr, "%s: %s\n", __FILE__, description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Create and pin an acute V in a context, optionally passing an explicit limit.
 * RU: Создать и закрепить острый угол в контексте с необязательным пределом. */
static FVM_Object *acute(FVM_Context *context, bool with_limit, double limit)
{
    FVM_Object *clip = 0;
    FVM_Value args[8], out;
    check(fvm_movieclip_create(context, "acute", 1, &clip) == FVM_OK && fvm_gc_pin(context, clip) == FVM_OK,
        "create an acute stroke clip");
    ss_args(args, 1, 0, 8);
    fvm_value_number(args + 2, 50);
    check(fvm_value_string(args + 6, "miter") == FVM_OK, "select the miter join");
    fvm_value_number(args + 7, limit);
    check(fvm_object_call(context, clip, "lineStyle", with_limit ? 8 : 7, args, &out) == FVM_OK, "set miter style");
    ss_xy(context, clip, "moveTo", 6, 60);
    ss_xy(context, clip, "lineTo", 16, 26);
    ss_xy(context, clip, "lineTo", 26, 60);
    return clip;
}


/* EN: Test geometric shape coverage at the center x=16 and the given ordinate.
 * RU: Проверить геометрическое попадание по x=16 с заданной ординатой. */
static bool hit(FVM_Context *context, FVM_Object *clip, double y)
{
    FVM_Value args[3], out;
    fvm_value_number(args, 16);
    fvm_value_number(args + 1, y);
    fvm_value_boolean(args + 2, 1);
    check(fvm_object_call(context, clip, "hitTest", 3, args, &out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN,
        "test the visible miter");
    return out.boolean != 0;
}


/* EN: Verify transparent coverage above the cut and semi-transparent red below it.
 * The samples lie inside the full coverage region for AGG and Cairo.
 * RU: Проверить прозрачность над отсечением и полупрозрачный красный под ним.
 * Обе точки подходят для растеризаторов AGG и Cairo. */
static void raster(FVM_Context *context, FVM_Object *clip, unsigned above, unsigned below)
{
    const unsigned width = 40, height = 64;
    unsigned char rgba[width * height * 4] = {0};
    FVM_RasterSurface surface = {rgba, width, height, width * 4};
    const FVM_Result result = fvm_movieclip_render(context, clip, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (result == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    check(result == FVM_OK, "render the acute join");
    const unsigned char *color = rgba + (below * width + 16) * 4;
    if (rgba[(above * width + 16) * 4 + 3])
    {
        fprintf(stderr, "%s: unexpected coverage above the clipping plane at row %u\n", __FILE__, above);
        exit(EXIT_FAILURE);
    }
    check(color[0] == 255 && !color[1] && !color[2] && color[3] >= 127 && color[3] <= 128,
        "apply stroke color and alpha once below the clipping plane");
}


/* EN: Check multiple limits measured on Flash Player 8, including default and clamps.
 * RU: Проверить измеренные в Flash Player 8 пределы, значение по умолчанию и отсечки. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "create runtime");
    ss_context(runtime, &context, 8);
    const double full_tip = 26 - 4 * std::sqrt(1256.0) / 10;
    const double limits[] = {0, -3, 1.5, 2, 4, 400};
    const double top[] = {14, 22, 20, 18, full_tip, full_tip};
    const unsigned above[] = {13, 21, 19, 17, 10, 10};
    const unsigned below[] = {15, 23, 21, 19, 15, 15};
    for (unsigned index = 0; index < sizeof(limits) / sizeof(limits[0]); ++index)
    {
        FVM_Object *clip = acute(context, index != 0, limits[index]);
        FVM_Value target, bounds;
        ref(&target, clip);
        check(fvm_object_call(context, clip, "getBounds", 1, &target, &bounds) == FVM_OK, "query the miter bounds");
        bound_near(bounds.object->properties["yMin"].number, top[index]);
        check(!hit(context, clip, top[index] - 0.1) && hit(context, clip, top[index] + 0.1),
            "shape hit follows the clipped edge");
        raster(context, clip, above[index], below[index]);
        FVM_Value cache;
        fvm_value_boolean(&cache, 1);
        check(fvm_object_set(context, clip, "cacheAsBitmap", &cache) == FVM_OK, "enable raster caching");
        raster(context, clip, above[index], below[index]);
        raster(context, clip, above[index], below[index]);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
