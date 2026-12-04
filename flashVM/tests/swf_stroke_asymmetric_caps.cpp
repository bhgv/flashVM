/* Copyright (c) 2026 bhgv
 * EN: Check both authored endpoints in raster, cache, bounds and shape queries.
 * RU: Проверить оба торца SWF в растре, кеше, границах и запросах попадания.
 */
#include "swf_stroke_bounds_fixture.hpp"


/* EN: Stop this case with the failed behavior. / RU: Указать нарушенное поведение. */
static void check_caps(bool ok, const char *description)
{
    if (!ok)
    {
        fprintf(stderr, "%s: %s\n", __FILE__, description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Encode a horizontal stroke, optionally in reverse path order.
 * RU: Закодировать горизонтальный штрих, при необходимости в обратном порядке. */
static Bytes asymmetric_shape(unsigned start, unsigned end, bool reverse, unsigned scale = 0)
{
    size_t style = 0;
    size_t style_end = 0;
    bs_shape(0x42, 80, false, false, 0, 7, &style);
    Bytes bytes = caps_shape(0, start, 0, 80, false, false, &style_end);
    bytes[style + 2] |= (unsigned char)(scale << 1);
    bytes[style + 3] = (unsigned char)end;
    if (reverse)
    {
        bytes.resize(style_end);
        Bits records;
        records.put(0, 4);
        records.put(1, 4);
        records.put(0, 1);
        records.put(9, 5);
        records.put(16, 5);
        records.put(280, 16);
        records.put(160, 16);
        records.put(1, 1);
        edge(records, -240, 0);
        records.put(0, 6);
        append(bytes, records.b);
    }
    return bytes;
}


/* EN: Check left and right cap samples at the stroke center and outside a round corner.
 * RU: Проверить левый и правый торцы на оси и вне круглого угла. */
static void verify_raster(FVM_Context *context, FVM_Object *root, unsigned left, unsigned right)
{
    const unsigned size = 16;
    unsigned char rgba[size * size * 4] = {0};
    FVM_RasterSurface surface = {rgba, size, size, size * 4};
    const FVM_Result result = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (result == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    check_caps(result == FVM_OK, "render an authored asymmetric stroke");
    const unsigned column[] = {1, 14};
    const unsigned corner[] = {0, 15};
    const unsigned cap[] = {left, right};
    check_caps(rgba[(7 * size + 8) * 4 + 3] == 128, "preserve center opacity");
    for (unsigned side = 0; side < 2; ++side)
    {
        const unsigned center_alpha = rgba[(7 * size + column[side]) * 4 + 3];
        const unsigned corner_alpha = rgba[(6 * size + corner[side]) * 4 + 3];
        check_caps(center_alpha == (cap[side] == 1 ? 0U : 128U), "use the correct cap extension");
        check_caps(cap[side] == 2 ? corner_alpha == 128 : corner_alpha < 128, "distinguish square and round corners");
    }
}


/* EN: Query the exact straight-stroke envelope and a point hit for each cap.
 * RU: Проверить точные границы прямого штриха и попадание в каждый торец. */
static void verify_geometry(FVM_Context *context, FVM_Object *root, unsigned left, unsigned right)
{
    FVM_PathBounds bounds;
    check_caps(clip_bounds(context, root, &bounds) == FVM_OK &&
        bounds.x_min == (left == 1 ? 2 : 0) && bounds.x_max == (right == 1 ? 14 : 16) &&
        bounds.y_min == 6 && bounds.y_max == 10, "measure independent cap extents");
    const unsigned cap[] = {left, right};
    const double sample[] = {0.25, 15.75};
    for (unsigned side = 0; side < 2; ++side)
    {
        FVM_Value args[3], hit;
        fvm_value_number(args, sample[side]);
        fvm_value_number(args + 1, 6.25);
        fvm_value_boolean(args + 2, 1);
        check_caps(fvm_object_call(context, root, "hitTest", 3, args, &hit) == FVM_OK &&
            hit.type == FVM_VALUE_BOOLEAN && !!hit.boolean == (cap[side] == 2), "keep the square-only corner hit");
    }
}


/* EN: A round start cannot extend past a nearby butt end on a short edge.
 * RU: Круглое начало не должно продолжать короткий отрезок за плоским концом. */
static void verify_short_edge()
{
    FVM_Path *path = hit_line(5, 8, 6, 8);
    const FVM_StrokeCaps cap(0, 1);
    FVM_PathBounds bounds;
    int has_segments = 0;
    check_caps(fvm_path_stroke_bounds_style(path, 10, cap, 0, &bounds, &has_segments) == FVM_OK &&
        has_segments && bounds.x_min == 0 && bounds.x_max == 6, "bound a half circle at the round start");
    int hit = 0;
    check_caps(fvm_path_hit_test_style(path, 8, 8, 10, 0, &hit, cap, 0) == FVM_OK && !hit,
        "honor the butt end of a short segment");
    fvm_path_destroy(path);
}


/* EN: Render an authored butt-ended stroke under a 2× by 3× matrix. Verify
 * both the world-space thickness and the opacity preserved by the raster cache.
 * RU: Отрисовать заданный в SWF штрих с плоскими торцами при масштабе 2× и 3×.
 * Проверить толщину на сцене и непрозрачность после кеширования. */
static void verify_authored_scale(FVM_Context *context, unsigned scale, unsigned width)
{
    FVM_Object *root = load(context, bs_tags(asymmetric_shape(1, 1, false, scale)), 1);
    tick(context, root);
    FVM_Object *node = display_node(root);
    const FVM_Affine matrix = {2, 0, 0, 3, 4, 0};
    check_caps(fvm_movieclip_set_matrix(context, node, &matrix) == FVM_OK, "scale the authored stroke");
    FVM_PathBounds bounds;
    check_caps(clip_bounds(context, root, &bounds) == FVM_OK &&
        bounds.x_min == 8 && bounds.x_max == 32 && bounds.y_min == 18 &&
        bounds.y_max == 30, "transform the authored bounds independently of stroke rendering");
    const unsigned size = 48;
    FVM_Value cache;
    fvm_value_boolean(&cache, 1);
    check_caps(fvm_object_set(context, node, "cacheAsBitmap", &cache) == FVM_OK, "cache the scaled authored stroke");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        unsigned char rgba[size * size * 4] = {0};
        FVM_RasterSurface surface = {rgba, size, size, size * 4};
        const FVM_Result result = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
        if (result == FVM_UNSUPPORTED)
        {
            return;
        }
#endif
        check_caps(result == FVM_OK, "render a scaled authored stroke");
        for (unsigned y = 0; y < size; ++y)
        {
            const unsigned expected = y >= 24 - width / 2 && y < 24 + width / 2 ? 128 : 0;
            check_caps(rgba[(y * size + 15) * 4 + 3] == expected, "preserve scaled width and opacity in the cache");
        }
    }
}


/* EN: Render an authored fractional-pixel contour with the LINESTYLE2 hint bit.
 * RU: Отрисовать дробный контур SWF с включённым битом привязки LINESTYLE2. */
static void verify_authored_hint(FVM_Context *context)
{
    size_t style = 0;
    size_t end = 0;
    bs_shape(0x42, 34, false, false, 0, 7, &style);
    Bytes bytes = caps_shape(0, 1, 0, 34, false, false, &end);
    bytes[style + 2] |= 1;
    bytes.resize(end);
    Bits records;
    records.put(0, 4);
    records.put(1, 4);
    records.put(0, 1);
    records.put(9, 5);
    records.put(11, 5);
    records.put(55, 11);
    records.put(216, 11);
    records.put(1, 1);
    edge(records, 210, 0);
    records.put(0, 6);
    append(bytes, records.b);
    FVM_Object *root = load(context, bs_tags(bytes), 1);
    tick(context, root);
    const unsigned size = 16;
    unsigned char rgba[size * size * 4] = {0};
    FVM_RasterSurface surface = {rgba, size, size, size * 4};
    const FVM_Result result = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (result == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    check_caps(result == FVM_OK, "render an authored pixel-hinted stroke");
    for (unsigned y = 0; y < size; ++y)
    {
        for (unsigned x = 0; x < size; ++x)
        {
            const unsigned cap = x == 2 || x == 13 ? 64 : 128;
            const unsigned expected = y == 10 && x >= 2 && x <= 13 ? cap : 0;
            check_caps(rgba[(y * size + x) * 4 + 3] == expected, "apply LINESTYLE2 hinting to width and anchors");
        }
    }
}


/* EN: Cover all six mixed pairs in both traversal directions and through bitmap caching.
 * RU: Проверить шесть разных пар в обоих направлениях и с растровым кешем. */
int main()
{
    verify_short_edge();
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    check_caps(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK, "create runtime");
    for (unsigned start = 0; start < 3; ++start)
    {
        for (unsigned end = 0; end < 3; ++end)
        {
            if (start == end)
            {
                continue;
            }
            for (unsigned reverse = 0; reverse < 2; ++reverse)
            {
                FVM_Object *root = load(context, bs_tags(asymmetric_shape(start, end, reverse != 0)), 1);
                tick(context, root);
                const unsigned left = reverse ? end : start;
                const unsigned right = reverse ? start : end;
                verify_geometry(context, root, left, right);
                verify_raster(context, root, left, right);
                FVM_Value cache;
                fvm_value_boolean(&cache, 1);
                check_caps(fvm_object_set(context, root, "cacheAsBitmap", &cache) == FVM_OK, "enable raster caching");
                verify_raster(context, root, left, right);
                verify_raster(context, root, left, right);
            }
        }
    }
    const unsigned authored_width[] = {10, 8, 12, 4};
    for (unsigned scale = 0; scale < sizeof(authored_width) / sizeof(authored_width[0]); ++scale)
    {
        verify_authored_scale(context, scale, authored_width[scale]);
    }
    verify_authored_hint(context);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
