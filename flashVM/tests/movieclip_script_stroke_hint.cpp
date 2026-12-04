/* Copyright (c) 2026 bhgv
 * EN: Check pixel-hinted stroke widths, fractional anchors and cached coverage.
 * RU: Проверить привязку толщины и дробных опорных точек штриха и покрытие из кеша.
 */
#include "script_stroke_fixture.hpp"


/* EN: Report the contract that failed in this process.
 * RU: Сообщить о нарушенном контракте этого процесса. */
static void check_hint(bool valid, const char *description)
{
    if (!valid)
    {
        fprintf(stderr, "%s: %s\n", __FILE__, description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Set a fractional width with butt caps and optional hinting on this clip.
 * RU: Задать дробную толщину с плоскими торцами и необязательной привязкой. */
static void style(FVM_Context *context, FVM_Object *clip, double width, bool hint)
{
    FVM_Value args[8], out;
    ss_args(args, 1, 0, width);
    fvm_value_boolean(args + 3, hint);
    check_hint(fvm_object_call(context, clip, "lineStyle", 8, args, &out) == FVM_OK, "set hinted stroke style");
}


/* EN: Check transition coverage at both fractional caps and every stroke row.
 * RU: Проверить покрытие обоих дробных торцов и каждой строки штриха. */
static void verify_hint_pixels(FVM_Context *context, FVM_Object *clip, unsigned left, unsigned right,
    unsigned top, unsigned thickness, bool partial_caps)
{
    const unsigned size = 32;
    unsigned char rgba[size * size * 4] = {0};
    FVM_RasterSurface surface = {rgba, size, size, size * 4};
    const FVM_Result result = fvm_movieclip_render(context, clip, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (result == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    check_hint(result == FVM_OK, "render with retained hinting");
    for (unsigned y = 0; y < size; ++y)
    {
        for (unsigned x = 0; x < size; ++x)
        {
            const unsigned alpha = rgba[4 * (y * size + x) + 3];
            if (y < top || y >= top + thickness || x < left || x > right)
            {
                check_hint(!alpha, "expected transparency outside the snapped contour");
            }
            else if (partial_caps && (x == left || x == right))
            {
                check_hint(alpha == 127 || alpha == 128, "expected half-pixel at the cap");
            }
            else
            {
                check_hint(alpha == 255, "expected full-pixel stroke coverage");
            }
        }
    }
}


/* EN: Test geometric hits on opposite sides of the indicated horizontal edge.
 * RU: Проверить попадания по обе стороны указанного горизонтального края. */
static void verify_hint_hit(FVM_Context *context, FVM_Object *clip, unsigned top, unsigned thickness)
{
    FVM_Value args[3], hit;
    fvm_value_number(args, 10);
    fvm_value_boolean(args + 2, 1);
    for (unsigned outside = 0; outside < 2; ++outside)
    {
        fvm_value_number(args + 1, top + thickness + (outside ? .15 : -.15));
        check_hint(fvm_object_call(context, clip, "hitTest", 3, args, &hit) == FVM_OK &&
            hit.type == FVM_VALUE_BOOLEAN && !!hit.boolean == !outside, "hit test follows the snapped edge");
    }
}


/* EN: Cover fractional widths, cache replay and anchors after a translation.
 * RU: Проверить дробные толщины, кеш и опорные точки после переноса. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    check_hint(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "create runtime");
    ss_context(runtime, &context);
    const double widths[] = {0, 1.7, 1.85, 1.9, 2.4, 2.9};
    const unsigned snapped_widths[] = {1, 1, 1, 2, 2, 3};
    for (unsigned i = 0; i < sizeof(widths) / sizeof(widths[0]); ++i)
    {
        FVM_Object *clip = 0;
        check_hint(fvm_movieclip_create(context, "hinted", 1, &clip) == FVM_OK && fvm_gc_pin(context, clip) == FVM_OK,
            "keep a hinted drawing");
        style(context, clip, widths[i], true);
        ss_xy(context, clip, "moveTo", 6.75, 10.8);
        ss_xy(context, clip, "lineTo", 26.25, 10.8);
        const unsigned thickness = snapped_widths[i];
        const bool odd = thickness % 2 != 0;
        const unsigned y = 11 - (thickness + 1) / 2;
        verify_hint_pixels(context, clip, odd ? 6 : 7, odd ? 26 : 25, y, thickness, odd);
        verify_hint_hit(context, clip, y, thickness);
        FVM_Value cache;
        fvm_value_boolean(&cache, 1);
        check_hint(fvm_object_set(context, clip, "cacheAsBitmap", &cache) == FVM_OK, "activate bitmap caching");
        verify_hint_pixels(context, clip, odd ? 6 : 7, odd ? 26 : 25, y, thickness, odd);
        verify_hint_pixels(context, clip, odd ? 6 : 7, odd ? 26 : 25, y, thickness, odd);
        const FVM_Affine matrix = {1, 0, 0, 1, .35, .35};
        check_hint(fvm_movieclip_set_matrix(context, clip, &matrix) == FVM_OK, "move the path across the pixel grid");
        verify_hint_pixels(context, clip, 7, 26, odd ? y + 1 : y, thickness, odd);
        verify_hint_hit(context, clip, odd ? y + 1 : y, thickness);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
