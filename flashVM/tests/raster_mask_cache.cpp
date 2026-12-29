/* Copyright (c) 2026 bhgv
 * EN: Verify SWF8 alpha mask composition and detached raster cache reuse.
 * RU: Сверка альфа-масок SWF8 и переиспользования независимого кэша растра.
 */
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "../src/core/runtime.hpp"
#include "../src/render/movie_raster.hpp"
#include "../src/render/movie_raster_cache.hpp"
#include "../src/standard/movieclip_viewport.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#if defined(FVM_HAS_FONTS) && defined(FVM_HAS_AGG)
#include "fixtures/font_data.h"
#ifdef RENDER_JOBS
#include "../src/render/movie_raster_text_halo.hpp"
#endif
#include <string>
#endif

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
namespace
{
const FVM_RasterColor transparent = {0, 0, 0, 0}; /* Empty background for exact pixel comparisons. */
const FVM_RasterColor red = {255, 0, 0, 255};       /* Initial paint used by detached replay. */


/* EN: Stop at a failed render or pixel check. / RU: Остановиться при ошибке отрисовки или проверки пикселя. */
void expect(bool success, const char *description)
{
    if (!success)
    {
        std::fprintf(stderr, "%s\n", description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Invoke a fixture script method in context. / RU: Вызвать тестовый метод объекта в context. */
FVM_Value call(FVM_Context *context, FVM_Object *object, const char *name, unsigned count, FVM_Value *arguments)
{
    FVM_Value result;
    expect(fvm_object_call(context, object, name, count, arguments, &result) == FVM_OK, name);
    return result;
}


/* EN: Draw a rectangle on a new named child of root. Return the attached script object.
 * RU: Нарисовать прямоугольник в новом именованном потомке root и вернуть прикреплённый объект. */
FVM_Value add_clip(FVM_Context *context, FVM_Object *root, const char *name, double depth,
    double right, double fill_alpha)
{
    FVM_Value args[2];
    fvm_value_string(args, name);
    fvm_value_number(args + 1, depth);
    const FVM_Value clip = call(context, root, "createEmptyMovieClip", 2, args);
    expect(clip.type == FVM_VALUE_OBJECT, "create a named child");
    fvm_value_number(args, 0xff0000);
    fvm_value_number(args + 1, fill_alpha);
    call(context, clip.object, "beginFill", 2, args);
    const double points[][2] = {{0, 0}, {right, 0}, {right, 6}, {0, 6}, {0, 0}};
    for (size_t i = 0; i < sizeof(points) / sizeof(*points); ++i)
    {
        fvm_value_number(args, points[i][0]);
        fvm_value_number(args + 1, points[i][1]);
        call(context, clip.object, i ? "lineTo" : "moveTo", 2, args);
    }
    call(context, clip.object, "endFill", 0, 0);
    return clip;
}


/* EN: Compare vector and alpha coverage for all target and mask cache settings.
 * RU: Сравнить контурное и альфа-покрытие при всех настройках кэша цели и маски. */
void script_mask(FVM_Context *context)
{
    FVM_Object *root = 0;
    expect(fvm_construct(context, "MovieClip", 0, 0, &root) == FVM_OK &&
        fvm_gc_pin(context, root) == FVM_OK, "create root clip");
    const FVM_Value target = add_clip(context, root, "target", 1, 8, 100);
    FVM_Value mask = add_clip(context, root, "mask", 2, 4, 50);
    call(context, target.object, "setMask", 1, &mask);

    const unsigned width = 8, height = 8;
    unsigned char rgba[width * height * 4];
    FVM_RasterSurface surface = {rgba, width, height, width * 4};
    const size_t inside = (2 * width + 2) * 4, outside = (2 * width + 5) * 4;
    for (unsigned flags = 0; flags < 4; ++flags)
    {
        FVM_Value cache;
        fvm_value_boolean(&cache, (flags & 1) != 0);
        expect(fvm_object_set(context, target.object, "cacheAsBitmap", &cache) == FVM_OK, "set target cache flag");
        fvm_value_boolean(&cache, (flags & 2) != 0);
        expect(fvm_object_set(context, mask.object, "cacheAsBitmap", &cache) == FVM_OK, "set mask cache flag");
        std::memset(rgba, 0, sizeof(rgba));
        const unsigned char expected[] = {255, 255, 0, 128};
        expect(fvm_movieclip_render(context, root, &surface) == FVM_OK &&
            rgba[inside] == (expected[flags] ? 255 : 0) && rgba[inside + 3] == expected[flags] && !rgba[outside + 3],
            "match coverage for each target and mask cache setting");
    }
    FVM_Value visible;
    fvm_value_boolean(&visible, 0);
    expect(fvm_object_set(context, mask.object, "_visible", &visible) == FVM_OK, "hide the mask clip");
    FVM_Value zero, filter, filters;
    fvm_value_number(&zero, 0);
    fvm_value_undefined(&filter);
    fvm_value_undefined(&filters);
    const FVM_Value blur_args[] = {zero, zero};
    filter.type = filters.type = FVM_VALUE_OBJECT;
    expect(fvm_construct(context, "flash.filters.BlurFilter", 2, blur_args, &filter.object) == FVM_OK &&
        fvm_gc_pin(context, filter.object) == FVM_OK, "create a neutral blur filter");
    expect(fvm_construct(context, "Array", 0, 0, &filters.object) == FVM_OK &&
        fvm_gc_pin(context, filters.object) == FVM_OK, "create the filter array");
    expect(fvm_object_set(context, filters.object, "0", &filter) == FVM_OK, "populate the filter array");
    expect(fvm_object_set(context, mask.object, "filters", &filters) == FVM_OK, "assign the filter array");
    expect(fvm_object_set(context, mask.object, "cacheAsBitmap", &visible) == FVM_OK, "rely on the filter cache");
    expect(fvm_gc_unpin(context, filters.object) == FVM_OK &&
        fvm_gc_unpin(context, filter.object) == FVM_OK, "release the filter inputs after assignment");

    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    FVM_MovieRaster *detached = 0;
    expect(fvm_movie_raster_capture(context, root, &identity, width, height, transparent, &detached) == FVM_OK &&
        fvm_movie_raster_draw(detached, &surface) == FVM_OK &&
        rgba[inside] == 255 && rgba[inside + 3] == 128 && !rgba[outside + 3],
        "preserve alpha-mask pixels in detached replay");
    fvm_movie_raster_destroy(detached);
    expect(fvm_gc_unpin(context, root) == FVM_OK, "release root clip");
}


/* EN: Change a numeric clip field without retaining script values.
 * RU: Изменить числовое поле клипа без удержания скриптовых значений. */
void number(FVM_Context *context, FVM_Object *clip, const char *name, double n)
{
    FVM_Value value;
    fvm_value_number(&value, n);
    expect(fvm_object_set(context, clip, name, &value) == FVM_OK, name);
}


#include "raster_ink_probe.inc"
#include "raster_desktop_retained_probe.inc"
#include "raster_text_rows_probe.inc"


/* EN: Compare incremental and complete paint for overlapping, reverse and
 * disjoint translations. Test fixed translucent rails, a varying stage
 * background and the live outline, with and without a complete tile cache.
 * RU: Сравнить покадровую и полную отрисовку при сдвиге, возврате и прыжке.
 * Проверить полупрозрачную полку, неоднородный фон и рамку с плитками и без них. */
void table_camera(FVM_Context *context, bool tiles, bool varying_background)
{
    FVM_Object *root = 0;
    expect(fvm_construct(context, "MovieClip", 0, 0, &root) == FVM_OK &&
        fvm_gc_pin(context, root) == FVM_OK, "create camera fixture root");
    if (varying_background)
    {
        const FVM_Value stage = add_clip(context, root, "stage", 0, 137, 40);
        number(context, stage.object, "_y", 8);
    }
    FVM_Value args[2];
    fvm_value_string(args, "table");
    fvm_value_number(args + 1, 1);
    FVM_Value table = call(context, root, "createEmptyMovieClip", 2, args);
    const FVM_Value first = add_clip(context, table.object, "first", 1, 21, 100);
    const FVM_Value entered = add_clip(context, table.object, "entering", 2, 10, 100);
    number(context, first.object, "_dragRasterKey", 1);
    number(context, first.object, "_dragRasterWidth", 21);
    number(context, first.object, "_dragRasterHeight", 6);
    number(context, first.object, "_x", 4);
    number(context, first.object, "_y", 2);
    number(context, entered.object, "_dragRasterKey", 2);
    number(context, entered.object, "_dragRasterWidth", 10);
    number(context, entered.object, "_dragRasterHeight", 6);
    number(context, entered.object, "_y", 19);
    number(context, table.object, "_dragRasterKey", FVM_DESKTOP_RASTER_WINDOWS);
    FVM_Value shelf = add_clip(context, root, "shelf", 2, 4, 50);
    FVM_Value outline = add_clip(context, root, "outline", 3, 5, 100);
    number(context, shelf.object, "_x", 17);
    FVM_Value cover = add_clip(context, root, "cover", 4, 8, 50);
    number(context, cover.object, "_x", 129);
    number(context, cover.object, "_y", 65);
    number(context, outline.object, "_dragRasterKey", FVM_DESKTOP_RASTER_INDICATOR);
    const FVM_Affine transform = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor background = {240, 240, 240, 255};
    const unsigned width = 137, height = 72, stride = (width + 3) * 4;
    unsigned char actual[stride * height], expected[stride * height];
    FVM_RasterSurface preview = {actual, width, height, stride};
    FVM_RasterSurface full = {expected, width, height, stride};
    FVM_MovieRaster *base = 0;
    FVM_MovieCamera *camera = 0;
    expect(fvm_movie_raster_capture(context, root, &transform, width, height, background, &base) == FVM_OK &&
        fvm_movie_camera_usable(base), "capture the stationary and moving painter ranges");
    if (tiles)
    {
        table_ink(context, root, entered.object, transform, background, preview);
        FVM_RasterCache *pane_cache = fvm_raster_cache_create(0);
        expect(pane_cache != 0, "allocate the fixture's pane paint cache");
        fvm_movie_raster_pane_cache(base, pane_cache);
        std::memset(expected, 0, sizeof(expected));
        expect(fvm_movie_raster_draw_desktop(base, &full) == FVM_OK,
            "prepare the original pane tile cache");
        // EN: Change the pane beneath a translucent shelf and compare padded surfaces.
        // RU: Изменить панель под полупрозрачной полкой и сравнить растры с отступами.
        std::memcpy(actual, expected, sizeof(actual));
        number(context, first.object, "_alpha", 50);
        FVM_MovieRaster *overlay = 0, *live = 0;
        const unsigned long hits = fvm_raster_cache_hits(pane_cache);
        expect(fvm_movie_raster_capture(context, first.object, &transform, width, height, background, &overlay) == FVM_OK &&
            fvm_movie_raster_overlay_backdrop(overlay, base, 1, 1) &&
            fvm_movie_raster_patch_desktop(overlay, &preview) == FVM_OK &&
            fvm_movie_raster_capture(context, root, &transform, width, height, background, &live) == FVM_OK &&
            fvm_movie_raster_draw_desktop(live, &full) == FVM_OK, "redraw the changed pane into the retained desktop");
        expect(!std::memcmp(actual, expected, sizeof(actual)),
            "match clipped pixels, overlapping shelf and row padding");
        expect(fvm_raster_cache_hits(pane_cache) == hits, "invalidate a pane prefix when its alpha changes");
        fvm_movie_raster_destroy(live);
        fvm_movie_raster_destroy(overlay);
        retained_prefix_hit(context, first.object, base, pane_cache, transform, background, preview, full);
        const FVM_Value nib = add_clip(context, first.object, "nib", 1, 4, 100);
        number(context, nib.object, "_x", 12);
        number(context, nib.object, "_y", 1);
        const int rect[4] = {15, 2, 21, 7};
        const unsigned char outside = 0x7f;
        std::memset(actual, outside, sizeof(actual));
        overlay = NULL;
        live = NULL;
        expect(fvm_movie_raster_capture(context, first.object, &transform, width, height, background, &overlay) == FVM_OK &&
            fvm_movie_raster_overlay_backdrop(overlay, base, 1, 1) &&
            fvm_movie_raster_patch_desktop_rect(overlay, &preview, rect) == FVM_OK &&
            fvm_movie_raster_capture(context, root, &transform, width, height, background, &live) == FVM_OK &&
            fvm_movie_raster_draw_desktop(live, &full) == FVM_OK, "paint only the supplied damage rectangle");
        for (unsigned y = 0; y < height; ++y)
        {
            for (unsigned byte = 0; byte < stride; ++byte)
            {
                const bool inside = y >= 2 && y < 7 && byte >= 15 * 4 && byte < 21 * 4;
                const unsigned at = y * stride + byte;
                expect(actual[at] == (inside ? expected[at] : outside), "only bounded patch pixels are written");
            }
        }
        fvm_movie_raster_destroy(live);
        fvm_movie_raster_destroy(overlay);
        fvm_raster_cache_release(pane_cache);
        call(context, nib.object, "removeMovieClip", 0, NULL);
        number(context, first.object, "_alpha", 100);
    }
    const int offsets[][2] = {{0, 0}, {3, -5}, {-4, -10}, {0, 0}, {-2, -80}, {-2, -81}, {0, 0}};
    for (size_t step = 0; step < sizeof(offsets) / sizeof(*offsets); ++step)
    {
        number(context, table.object, "_x", offsets[step][0]);
        number(context, table.object, "_y", offsets[step][1]);
        number(context, outline.object, "_y", 4 + step);
        FVM_MovieRaster *live = 0, *mark = 0;
        int damage[4];
        expect(fvm_movie_raster_capture(context, outline.object, &transform, width, height, background, &mark) == FVM_OK &&
            fvm_movie_camera_draw(&camera, base, mark, offsets[step][0], offsets[step][1], &preview, damage) == FVM_OK &&
            fvm_movie_raster_capture(context, root, &transform, width, height, background, &live) == FVM_OK &&
            fvm_movie_raster_draw(live, &full) == FVM_OK, "draw a shifted preview and independent full frame");
        if (tiles && step == 5)
        {
            expect(damage[0] >= 0 && damage[2] - damage[0] <= 12 && damage[3] - damage[1] <= 14,
                "empty desktop camera touches only the indicator rectangle");
        }
        else if (tiles && step)
        {
            expect(damage[0] >= 0 && damage[2] < (int)width && damage[3] < (int)height,
                "move and repaint only the window and indicator bounds");
        }
        else
        {
            expect(damage[0] == -1, "first or unsupported camera preview must initialize the whole frame");
        }
        for (unsigned row = 0; row < height; ++row)
        {
            expect(!std::memcmp(actual + row * stride, expected + row * stride, width * 4),
                "match shifted pixels, exposed pixels and fixed translucent chrome");
        }
        if (tiles)
        {
            FVM_MovieRaster *settled = fvm_movie_camera_settle(camera, mark, offsets[step][0], offsets[step][1]);
            FVM_DesktopDamage recorded;
            recorded.index = (size_t)-1;
            expect(settled && fvm_movie_camera_usable(settled) &&
                fvm_movie_raster_pane_damage(settled, 1, &recorded) &&
                recorded.x == 2 + offsets[step][0] && recorded.y == offsets[step][1],
                "adopt translated hit bounds and keep a camera-ready stack");
            expect(fvm_movie_raster_draw_desktop(settled, &full) == FVM_OK,
                "compose the adopted stack without the live scene");
            for (unsigned row = 0; row < height; ++row)
            {
                expect(!std::memcmp(actual + row * stride, expected + row * stride, width * 4),
                    "settled stack matches displayed camera pixels");
            }
            if (step == 1)
            {
                unsigned char patched[stride * height];
                std::memcpy(patched, actual, sizeof(patched));
                FVM_RasterSurface patch = {patched, width, height, stride};
                FVM_MovieRaster *overlay = 0, *oracle = 0;
                number(context, first.object, "_alpha", 50);
                expect(recorded.y < 0 && recorded.y + (int)recorded.height > 0 &&
                    fvm_movie_raster_capture(context, first.object, &transform, width, height, background, &overlay) == FVM_OK &&
                    fvm_movie_raster_overlay_at(overlay, settled, &recorded, 1) &&
                    fvm_movie_raster_patch_desktop(overlay, &patch) == FVM_OK &&
                    fvm_movie_raster_capture(context, root, &transform, width, height, background, &oracle) == FVM_OK &&
                    fvm_movie_raster_draw(oracle, &full) == FVM_OK, "repaint a clipped pane after settling");
                for (unsigned row = 0; row < height; ++row)
                {
                    expect(!std::memcmp(patched + row * stride, expected + row * stride, width * 4),
                        "clipped damage matches a complete live raster");
                }
                fvm_movie_raster_destroy(oracle);
                fvm_movie_raster_destroy(overlay);
                number(context, first.object, "_alpha", 100);
            }
            if (step == 0)
            {
                FVM_MovieCamera *next = 0;
                expect(fvm_movie_camera_draw(&next, settled, mark, 0, 0, &full, 0) == FVM_OK,
                    "start the next camera from the adopted stack");
                fvm_movie_camera_destroy(next);
            }
            fvm_movie_raster_destroy(settled);
        }
        fvm_movie_raster_destroy(live);
        fvm_movie_raster_destroy(mark);
    }
    fvm_movie_camera_destroy(camera);
    fvm_movie_raster_destroy(base);
    expect(fvm_gc_unpin(context, root) == FVM_OK, "release the camera fixture");
}


/* EN: Create an owned rectangle from the origin to right and bottom.
 * RU: Создать прямоугольник от начала координат до right и bottom. */
FVM_Path *rectangle(double right, double bottom = 4)
{
    const FVM_PathCommand edges[] = {
        {FVM_PATH_MOVE, {0, 0, 0}, {0, 0, 0}}, {FVM_PATH_LINE, {right, 0, 0}, {0, 0, 0}},
        {FVM_PATH_LINE, {right, 0, 0}, {bottom, 0, 0}}, {FVM_PATH_LINE, {0, 0, 0}, {bottom, 0, 0}},
        {FVM_PATH_CLOSE, {0, 0, 0}, {0, 0, 0}}
    };
    FVM_Path *path = 0;
    expect(fvm_path_create(&path) == FVM_OK, "allocate a rectangular path");
    for (size_t i = 0; i < sizeof(edges) / sizeof(*edges); ++i)
    {
        expect(fvm_path_add(path, edges + i) == FVM_OK, "append an edge");
    }
    return path;
}


/* EN: Draw an isolated masked group repeatedly. Changing only the mask must invalidate its key.
 * RU: Повторно отрисовать изолированную группу. Смена одной маски должна обновить ключ. */
void masked_layer_cache()
{
    FVM_RasterCache *cache = fvm_raster_cache_create(0);
    expect(cache != 0, "allocate the cache");
    FVM_Path *content = rectangle(6);
    unsigned char pixels[8 * 4 * 4], initial[sizeof(pixels)];
    FVM_RasterSurface surface = {pixels, 8, 4, 8 * 4};
    for (unsigned pass = 0; pass < 3; ++pass)
    {
        FVM_MovieRaster *owner = fvm_movie_raster_create(8, 4, transparent);
        FVM_MovieRaster *outer = 0, *mask = 0, *group = 0;
        fvm_detail::vector<FVM_DisplayFilter> filters;
        FVM_Path *contour = rectangle(pass < 2 ? 3 : 5);
        expect(owner && fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, filters, &outer, cache, false) == FVM_OK &&
            fvm_movie_raster_mask(outer, &mask) == FVM_OK &&
            fvm_movie_raster_path(mask, contour, red, 0, 0, false) == FVM_OK &&
            fvm_movie_raster_masked(outer, &mask, 1, &group) == FVM_OK &&
            fvm_movie_raster_path(group, content, red, 0, 0, false) == FVM_OK &&
            fvm_movie_raster_draw(owner, &surface) == FVM_OK, "replay an isolated masked recording");
        fvm_path_destroy(contour);
        fvm_movie_raster_destroy(owner);
        if (!pass)
        {
            std::memcpy(initial, pixels, sizeof(pixels));
        }
        else
        {
            expect((std::memcmp(initial, pixels, sizeof(pixels)) == 0) == (pass == 1) &&
                fvm_raster_cache_hits(cache) == 1, "reuse only matching mask coverage");
        }
    }
    fvm_path_destroy(content);
    fvm_raster_cache_release(cache);
}


/* EN: Repeat detached bitmap capture with matching and changed deferred paint.
 * RU: Повторить независимую запись растра с совпавшей и изменённой отложенной отрисовкой. */
void deferred_cache()
{
    FVM_RasterCache *cache = fvm_raster_cache_create(0);
    expect(cache != 0, "allocate a deferred layer cache");
    FVM_Path *path = rectangle(4);
    unsigned char pixels[4 * 4 * 4];
    FVM_RasterSurface target = {pixels, 4, 4, 4 * 4};
    for (unsigned pass = 0; pass < 3; ++pass)
    {
        const FVM_RasterColor green = {0, 255, 0, 255};
        FVM_MovieRaster *commands = fvm_movie_raster_create(4, 4, pass < 2 ? red : green);
        expect(commands != 0, "record deferred bitmap input");
        FVM_DeferredRaster *image = fvm_deferred_raster_create(commands, 4, 4);
        expect(image != 0, "own deferred bitmap input");
        FVM_MovieRaster *owner = fvm_movie_raster_create(4, 4, transparent), *group = 0;
        FVM_RasterSurface deferred = {0, 4, 4, 4 * 4};
        FVM_BitmapPaint style;
        expect(fvm_bitmap_paint_init(&style) == FVM_OK, "initialize identity bitmap sampling");
        style.source = &deferred;
        fvm_detail::vector<FVM_DisplayFilter> filters;
        expect(owner && fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, filters, &group, cache, true) == FVM_OK &&
            fvm_movie_raster_bitmap(group, path, &style, 0, 0, false, FVM_STROKE_CAP_ROUND,
                FVM_STROKE_JOIN_ROUND, image) == FVM_OK, "record a compact deferred bitmap");
        fvm_deferred_raster_release(image);
        expect(fvm_movie_raster_draw(owner, &target) == FVM_OK &&
            pixels[pass < 2 ? 0 : 1] == 255 && fvm_raster_cache_hits(cache) == (pass ? 1UL : 0UL),
            "replay or reuse resolved deferred pixels");
        fvm_movie_raster_destroy(owner);
    }
    fvm_path_destroy(path);
    fvm_raster_cache_release(cache);
}


/* EN: Render an entirely offscreen source with an effect still crossing the viewport.
 * RU: Нарисовать источник за границей окна, если результат фильтра её пересекает. */
void offscreen_filter()
{
    FVM_Path *path = rectangle(2);
    FVM_Path *shifted = 0;
    const FVM_Affine transform = {1, 0, 0, 1, -3, 0};
    expect(fvm_path_create(&shifted) == FVM_OK && fvm_path_append(shifted, path, &transform) == FVM_OK,
        "move source completely offscreen");
    FVM_Path *oversized = rectangle(2000, 1000);
    FVM_DisplayFilter blur;
    blur.kind = FVM_FILTER_BLUR;
    blur.blur_x = 8;
    blur.blur_y = 0;
    blur.passes = 1;
    unsigned char rgba[4 * 4 * 4];
    FVM_RasterSurface target = {rgba, 4, 4, 4 * 4};
    for (unsigned attempt = 0; attempt < 2; ++attempt)
    {
        FVM_MovieRaster *owner = fvm_movie_raster_create(4, 4, transparent), *group = 0;
        const FVM_Path *source = attempt ? oversized : shifted;
        fvm_detail::vector<FVM_DisplayFilter> filters;
        filters.push_back(blur);
        expect(owner && fvm_movie_raster_effect(owner, FVM_BLEND_NORMAL, filters, &group, 0, false) == FVM_OK &&
            fvm_movie_raster_path(group, source, red, 0, 0, false) == FVM_OK &&
            fvm_movie_raster_draw(owner, &target) == FVM_OK && rgba[0] == 255 && rgba[3],
            "include the offscreen source or retry on the visible surface");
        expect(attempt || !rgba[15], "keep pixels beyond the blur transparent");
        fvm_movie_raster_destroy(owner);
    }
    fvm_path_destroy(oversized);
    fvm_path_destroy(shifted);
    fvm_path_destroy(path);
}
}
#endif


/* EN: Run the fixtures when a raster backend is configured.
 * RU: Выполнить проверки при наличии растрового бэкенда. */
int main()
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK,
        "initialize VM for mask checks");
    script_mask(context);
#if defined(FVM_HAS_FONTS) && defined(FVM_HAS_AGG)
    source_text_rows(context);
#endif
    retained_desktop_test(context);
    table_camera(context, false, false);
    table_camera(context, true, false);
    table_camera(context, true, true);
    masked_layer_cache();
    deferred_cache();
    offscreen_filter();
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
#endif
    return EXIT_SUCCESS;
}
