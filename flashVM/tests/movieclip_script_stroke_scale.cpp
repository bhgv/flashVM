/* Copyright (c) 2026 bhgv
 * EN: Verify measured Flash 8 width modes through raster, cache and shape queries.
 * RU: Проверить измеренные в Flash 8 режимы толщины в растре, кеше и запросах фигуры.
 */
#include "script_stroke_fixture.hpp"


/* EN: Report the contract that failed in this process.
 * RU: Сообщить о нарушенном контракте этого процесса. */
static void expect_scale(bool valid, const char *description)
{
    if (!valid)
    {
        fprintf(stderr, "%s: %s\n", __FILE__, description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Draw one 24-pixel segment centered on the clip origin and retain the clip.
 * RU: Провести отрезок длиной 24 пикселя по центру координат и закрепить клип. */
static FVM_Object *scale_clip(FVM_Context *context, FVM_Object *stage, unsigned depth, const char *mode, double width = 8)
{
    FVM_Value args[8], out;
    expect_scale(fvm_value_string(args, width ? mode : "hairline") == FVM_OK, "name the scale test clip");
    fvm_value_number(args + 1, depth);
    expect_scale(fvm_object_call(context, stage, "createEmptyMovieClip", 2, args, &out) == FVM_OK &&
        out.type == FVM_VALUE_OBJECT, "attach a scale test clip to the stage");
    FVM_Object *clip = out.object;
    ss_args(args, 1, 0, width);
    expect_scale(fvm_value_string(args + 4, mode) == FVM_OK &&
        fvm_object_call(context, clip, "lineStyle", 8, args, &out) == FVM_OK, "select a width mode");
    ss_xy(context, clip, "moveTo", -12, 0);
    ss_xy(context, clip, "lineTo", 12, 0);
    return clip;
}


/* EN: Measure alpha coverage per unit of centerline length, in device pixels.
 * RU: Измерить альфа-покрытие на единицу длины оси, в экранных пикселях. */
static void verify_pixels(FVM_Context *context, FVM_Object *clip, double length, double width)
{
    const unsigned size = 136;
    unsigned char rgba[size * size * 4] = {0};
    FVM_RasterSurface surface = {rgba, size, size, size * 4};
    const FVM_Result result = fvm_movieclip_render(context, clip, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (result == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    expect_scale(result == FVM_OK, "render a scaled stroke");
    double coverage = 0;
    for (size_t sample = 3; sample < sizeof(rgba); sample += 4)
    {
        coverage += rgba[sample];
    }
    expect_scale(std::fabs(coverage / (255 * length) - width) < 0.08, "match the measured stroke thickness");
}


/* EN: Query the transformed authored envelope and sample the visible stroke edge.
 * RU: Проверить преобразованные авторские границы и точки у края штриха. */
static void verify_queries(FVM_Context *context, FVM_Object *clip, FVM_Object *stage,
    const FVM_Affine &matrix, double scale_x, double width)
{
    const double normal_x = -matrix.yx / scale_x;
    const double normal_y = matrix.xx / scale_x;
    FVM_Value args[3], out;
    const double radius = width / 2;
    if (!matrix.xy && !matrix.yx)
    {
        ref(args, stage);
        expect_scale(fvm_object_call(context, clip, "getBounds", 1, args, &out) == FVM_OK,
            "measure the transformed authored bounds");
        const double x_span = 12 * std::fabs(matrix.xx);
        const double y_span = 4 * std::fabs(matrix.yy);
        bound_near(out.object->properties["xMin"].number, matrix.x0 - x_span);
        bound_near(out.object->properties["xMax"].number, matrix.x0 + x_span);
        bound_near(out.object->properties["yMin"].number, matrix.y0 - y_span);
        bound_near(out.object->properties["yMax"].number, matrix.y0 + y_span);
    }
    for (unsigned outside = 0; outside < 2; ++outside)
    {
        const double distance = radius + (outside ? 0.2 : -0.2);
        fvm_value_number(args, matrix.x0 + normal_x * distance);
        fvm_value_number(args + 1, matrix.y0 + normal_y * distance);
        fvm_value_boolean(args + 2, 1);
        expect_scale(fvm_object_call(context, clip, "hitTest", 3, args, &out) == FVM_OK &&
            out.type == FVM_VALUE_BOOLEAN && !!out.boolean == !outside, "hit test follows the stroke edge");
    }
}


/* EN: Reuse each clip through orthogonal, swapped and signed rotated scales.
 * RU: Повторно использовать клип при прямых, переставленных и знаковых поворотах осей. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect_scale(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "create runtime");
    ss_context(runtime, &context, 8);
    FVM_Object *stage = 0;
    expect_scale(fvm_movieclip_create(context, "stage", 1, &stage) == FVM_OK && fvm_gc_pin(context, stage) == FVM_OK,
        "retain the stage coordinate space");
    const double root_three = std::sqrt(3.0);
    const FVM_Affine transforms[] = {
        {2, 0, 0, 3, 68, 68}, {3, 0, 0, 2, 68, 68}, {0, 2, -3, 0, 68, 68},
        {root_three, 1, -1.5, 1.5 * root_three, 68, 68},
        {root_three, -1, 1.5, 1.5 * root_three, 68, 68},
        {1, root_three, -1.5 * root_three, 1.5, 68, 68},
        {1, -root_three, 1.5 * root_three, 1.5, 68, 68}
    };
    const char *mode[] = {"normal", "none", "horizontal", "vertical"};
    const double widths[][4] = {
        {20, 8, 24, 16}, {20, 8, 16, 24}, {20, 8, 16, 1},
        {20, 8, 28.784609690826528, 1.856406460551018},
        {20, 8, 12.784609690826528, 25.856406460551018},
        {20, 8, 25.856406460551018, 1}, {20, 8, 1, 28.784609690826528}
    };
    for (unsigned option = 0; option < sizeof(mode) / sizeof(mode[0]); ++option)
    {
        FVM_Object *clip = scale_clip(context, stage, 2 * option + 1, mode[option]);
        FVM_Object *hairline = scale_clip(context, stage, 2 * option + 2, mode[option], 0);
        for (unsigned index = 0; index < sizeof(transforms) / sizeof(transforms[0]); ++index)
        {
            const FVM_Affine &matrix = transforms[index];
            const double scale_x = index == 1 ? 3 : 2;
            const double width = widths[index][option];
            expect_scale(fvm_movieclip_set_matrix(context, clip, &matrix) == FVM_OK &&
                fvm_movieclip_set_matrix(context, hairline, &matrix) == FVM_OK, "apply the measured transform");
            verify_queries(context, clip, stage, matrix, scale_x, width);
            verify_pixels(context, clip, 24 * scale_x, width);
            verify_pixels(context, hairline, 24 * scale_x, 1);
            FVM_Value cache;
            fvm_value_boolean(&cache, 1);
            expect_scale(fvm_object_set(context, clip, "cacheAsBitmap", &cache) == FVM_OK, "enable raster caching");
            verify_pixels(context, clip, 24 * scale_x, width);
            verify_pixels(context, clip, 24 * scale_x, width);
        }
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
