/* Copyright (c) 2026 bhgv
 * EN: Check displacement modes, portable filter state, render capture and bitmap shade bounds.
 * RU: Проверить режимы смещения, перенос фильтра, снимок рендера и границы растровых теней.
 */
#define FVM_BITMAP_FIXTURE_ONLY
#include "standard_bitmap.cpp"
#include "flashvm/exception.h"
#include "../src/render/movie_raster.hpp"
#include "../src/render/movie_raster_cache.hpp"
#include <cstring>

namespace
{


/* EN: Stop at the failed condition. / RU: Остановить тест на первом нарушенном условии. */
void expect(bool success, const char *description)
{
    if (!success)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Construct and retain a requested object. / RU: Создать и удержать запрошенный объект. */
FVM_Object *instance(FVM_Context *context, const char *name, unsigned int argc = 0, const FVM_Value *argv = 0)
{
    FVM_Object *out = 0;
    expect(fvm_construct(context, name, argc, argv, &out) == FVM_OK && fvm_gc_pin(context, out) == FVM_OK, name);
    return out;
}


/* EN: Wrap a scalar argument. / RU: Обернуть числовой аргумент. */
FVM_Value num(double number)
{
    FVM_Value value;
    fvm_value_number(&value, number);
    return value;
}


/* EN: Read a property without assuming the value type. / RU: Прочитать свойство без предположения о типе. */
FVM_Value property(FVM_Context *context, FVM_Object *object, const char *name)
{
    FVM_Value value;
    expect(fvm_object_get(context, object, name, &value) == FVM_OK, name);
    return value;
}


/* EN: Assign an ordinary numeric property. / RU: Записать числовое свойство. */
void set_number(FVM_Context *context, FVM_Object *object, const char *name, double number)
{
    FVM_Value value;
    fvm_value_number(&value, number);
    expect(fvm_object_set(context, object, name, &value) == FVM_OK, name);
}


/* EN: Construct a Point or Rectangle from a copied numeric tuple.
 * RU: Создать Point или Rectangle из скопированного числового набора. */
FVM_Object *geometry(FVM_Context *context, const char *name, unsigned int count, const double *tuple)
{
    FVM_Value values[4];
    for (unsigned int i = 0; i < count; ++i)
    {
        fvm_value_number(values + i, tuple[i]);
    }
    return instance(context, name, count, values);
}


/* EN: Point to a bitmap destination or map origin. / RU: Задать начало назначения или карты. */
FVM_Object *point(FVM_Context *context, double x, double y)
{
    const double tuple[] = {x, y};
    return geometry(context, "flash.geom.Point", 2, tuple);
}


/* EN: Prepare a source rectangle. / RU: Подготовить прямоугольник источника. */
FVM_Object *rect(FVM_Context *context, double x, double y, double w, double h)
{
    const double tuple[] = {x, y, w, h};
    return geometry(context, "flash.geom.Rectangle", 4, tuple);
}


/* EN: Construct an AVM1 displacement filter with a red-channel horizontal offset.
 * RU: Создать фильтр AVM1 с горизонтальным смещением по красному каналу. */
FVM_Object *warp(FVM_Context *context, FVM_Object *map, double scale = 8)
{
    FVM_Value args[] = {ref(map), ref(point(context, 0, 0)), num(1), num(0), num(scale), num(0)};
    return instance(context, "flash.filters.DisplacementMapFilter", 6, args);
}


/* EN: Run applyFilter through the standard BitmapData method. / RU: Вызвать штатный BitmapData.applyFilter. */
FVM_Value apply(FVM_Context *context, FVM_Object *dst, FVM_Object *src, FVM_Object *box, FVM_Object *at,
    FVM_Object *filter)
{
    const FVM_Value args[] = {ref(src), ref(box), ref(at), ref(filter)};
    return call(context, dst, "applyFilter", 4, args);
}


/* EN: Throw the configured value during numeric coercion.
 * RU: Бросить переданное значение при преобразовании координаты в число. */
FVM_Result fail_coordinate(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *,
    void *userdata)
{
    return fvm_exception_raise(context, static_cast<const FVM_Value *>(userdata));
}


/* EN: Change the vertical coordinate during horizontal coercion.
 * RU: Изменить вертикальную координату при преобразовании горизонтальной. */
FVM_Result change_coordinate(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out,
    void *userdata)
{
    const FVM_Value y = num(9);
    *out = num(7);
    return fvm_object_set(context, static_cast<FVM_Object *>(userdata), "y", &y);
}


/* EN: Observe both failed axes and the first exception through the native setter.
 * RU: Проверить обе ошибочные координаты и первое исключение через сеттер. */
void point_exception(FVM_Context *context)
{
    FVM_Object *filter = instance(context, "flash.filters.DisplacementMapFilter");
    FVM_Object *coordinate_x = instance(context, "Object"), *coordinate_y = instance(context, "Object");
    FVM_Object *pair = instance(context, "Object");
    FVM_Value first, second;
    expect(fvm_value_string(&first, "left") == FVM_OK && fvm_value_string(&second, "right") == FVM_OK &&
        fvm_object_define_method_rooted(context, coordinate_x, "valueOf", fail_coordinate, &first, 0) == FVM_OK &&
        fvm_object_define_method_rooted(context, coordinate_y, "valueOf", fail_coordinate, &second, 0) == FVM_OK,
        "create two fallible coordinates");
    const FVM_Value x = ref(coordinate_x), y = ref(coordinate_y), argument = ref(pair);
    expect(fvm_object_set(context, pair, "x", &x) == FVM_OK && fvm_object_set(context, pair, "y", &y) == FVM_OK &&
        fvm_object_set(context, filter, "mapPoint", &argument) == FVM_EXCEPTION, "propagate mapPoint exception");
    FVM_Value error;
    expect(fvm_exception_get(context, &error) == FVM_OK && error.type == FVM_VALUE_STRING &&
        !std::strcmp(error.string, "left") && fvm_exception_clear(context) == FVM_OK, "preserve first exception");
    const FVM_Value result = property(context, filter, "mapPoint");
    expect(result.type == FVM_VALUE_OBJECT && get(context, result.object, "x") == -2147483648.0 &&
        get(context, result.object, "y") == -2147483648.0, "store both fallback coordinates");

    expect(fvm_object_define_method_rooted(context, coordinate_x, "valueOf", change_coordinate, pair, pair) == FVM_OK &&
        fvm_object_set(context, filter, "mapPoint", &argument) == FVM_OK, "read the vertical value after coercing x");
    const FVM_Value changed = property(context, filter, "mapPoint");
    expect(changed.type == FVM_VALUE_OBJECT && get(context, changed.object, "x") == 7 &&
        get(context, changed.object, "y") == 9, "coercion observes the live coordinate pair");
}


/* EN: Verify all edge modes, aliased writes and fractional alpha-safe sampling.
 * RU: Проверить четыре режима границы, наложение и дробную выборку с альфой. */
void bitmap_displacement(FVM_Context *context)
{
    FVM_Object *src = bitmap(context, 4, 1, true, 0);
    FVM_Object *dst = bitmap(context, 4, 1, true, 0);
    FVM_Object *map = bitmap(context, 4, 1, false, 0xffc08080);
    const unsigned long palette[] = {0xffff0000UL, 0xff00ff00UL, 0xff0000ffUL, 0xffffffffUL};
    for (unsigned int i = 0; i < 4; ++i)
    {
        write(context, src, i, 0, palette[i]);
    }
    FVM_Object *filter = warp(context, map);
    FVM_Object *box = rect(context, 0, 0, 4, 1), *at = point(context, 0, 0);
    const char *const modes[] = {"wrap", "clamp", "ignore", "color"};
    const unsigned long boundary[] = {palette[0], palette[3], palette[2], 0xffff00ffUL};
    set_number(context, filter, "color", 0xff00ff);
    set_number(context, filter, "alpha", 1);
    for (unsigned int i = 0; i < 4; ++i)
    {
        FVM_Value mode;
        expect(fvm_value_string(&mode, modes[i]) == FVM_OK && fvm_object_set(context, filter, "mode", &mode) == FVM_OK,
            "set displacement boundary mode");
        apply(context, dst, src, box, at, filter);
        expect(read(context, dst, 0, 0) == palette[2] && read(context, dst, 1, 0) == palette[3] &&
            read(context, dst, 2, 0) == boundary[i], "evaluate displacement and edge policy");
    }
    FVM_Value map_point = ref(point(context, 1, 0));
    expect(fvm_object_set(context, filter, "mapPoint", &map_point) == FVM_OK, "offset the map");
    apply(context, src, src, box, at, filter);
    expect(read(context, src, 0, 0) == palette[0] && read(context, src, 1, 0) == palette[3],
        "use a snapshot when destination is the source");

    FVM_Object *half = warp(context, map, 2);
    write(context, src, 0, 0, 0xffff0000);
    write(context, src, 1, 0, 0);
    apply(context, dst, src, box, at, half);
    expect(read(context, dst, 0, 0) == 0x80ff0000UL, "premultiplied sampling preserves the red at half alpha");
}


/* EN: Verify shade bounds, an opaque destination error and pixels from outside sourceRect.
 * RU: Проверить границы тени, ошибку для непрозрачного назначения и пиксели вне sourceRect. */
void bitmap_shade(FVM_Context *context)
{
    FVM_Object *src = bitmap(context, 5, 5, true, 0);
    FVM_Object *dst = bitmap(context, 7, 7, true, 0);
    FVM_Object *opaque = bitmap(context, 7, 7, false, 0);
    write(context, src, 1, 1, 0xffff0000);
    const FVM_Value options[] = {num(1), num(0), num(0x00ff00), num(1), num(0), num(0)};
    FVM_Object *shadow = instance(context, "flash.filters.DropShadowFilter", 6, options);
    FVM_Object *box = rect(context, 1, 1, 1, 1), *at = point(context, 3, 3);
    const FVM_Value bounds[] = {ref(box), ref(shadow)};
    FVM_Value affected = call(context, src, "generateFilterRect", 2, bounds);
    expect(affected.type == FVM_VALUE_OBJECT && get(context, affected.object, "x") == 1 &&
        get(context, affected.object, "y") == 1 && get(context, affected.object, "width") == 2 &&
        get(context, affected.object, "height") == 1, "expand shadow bounds toward its offset");
    expect(apply(context, opaque, src, box, at, shadow).number == -6, "require transparent shade destination");
    apply(context, dst, src, box, at, shadow);
    expect(read(context, dst, 3, 3) == 0xffff0000UL && read(context, dst, 4, 3) == 0xff00ff00UL &&
        read(context, dst, 5, 3) == 0, "draw source and shifted shadow at the destination");
    FVM_Object *outside = rect(context, 2, 1, 1, 1);
    apply(context, dst, src, outside, point(context, 1, 1), shadow);
    expect(read(context, dst, 1, 1) == 0xff00ff00UL, "read the shadow's source pixel outside sourceRect");
}


/* EN: Check display capture and graph transport while the live map changes after capture.
 * RU: Проверить перенос эффекта и независимость записи после изменения карты. */
void display_capture(FVM_Runtime *runtime, FVM_Context *context)
{
    FVM_Object *src = bitmap(context, 4, 2, true, 0xffff0000);
    FVM_Object *map = bitmap(context, 4, 2, false, 0xffc08080);
    for (unsigned int y = 0; y < 2; ++y)
    {
        write(context, src, 0, y, 0);
        write(context, src, 1, y, 0xff00ff00);
    }
    FVM_Object *clip = instance(context, "MovieClip");
    const FVM_Value bitmap_args[] = {ref(src), num(1)};
    call(context, clip, "attachBitmap", 2, bitmap_args);
    FVM_Object *filter = warp(context, map, 4);
    FVM_Object *list = instance(context, "Array");
    const FVM_Value effect = ref(filter), array = ref(list), original = ref(clip);
    expect(!property(context, clip, "cacheAsBitmap").boolean &&
        fvm_object_set(context, list, "0", &effect) == FVM_OK &&
        fvm_object_set(context, clip, "filters", &array) == FVM_OK, "assign script filter to a clip");
    expect(property(context, clip, "cacheAsBitmap").boolean, "filters require cacheAsBitmap");
    set_number(context, filter, "componentX", 0);
    const FVM_Value copies = property(context, clip, "filters");
    const FVM_Value captured = property(context, copies.object, "0");
    const FVM_Value clone = call(context, captured.object, "clone");
    expect(captured.object != filter && clone.object != captured.object &&
        get(context, clone.object, "componentX") == 1 &&
        property(context, clone.object, "mapBitmap").object == map, "independent settings, shared live map");

    unsigned char output[8 * 4 * 4] = {0};
    FVM_RasterSurface surface = {output, 8, 4, 8 * 4};
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor zero = {0, 0, 0, 0};
    FVM_MovieRaster *recording = 0;
    expect(fvm_movie_raster_capture(context, clip, &identity, 8, 4, zero, &recording) == FVM_OK,
        "capture detached displacement");
    unsigned char *wire = 0;
    size_t size = 0;
    expect(fvm_value_serialize(context, &original, &wire, &size) == FVM_OK, "serialize displacement display state");
    FVM_Context *receiver = 0;
    FVM_Value restored;
    expect(fvm_context_create(runtime, &receiver) == FVM_OK && fvm_standard_install(receiver) == FVM_OK &&
        fvm_value_deserialize(receiver, wire, size, &restored) == FVM_OK, "restore a copied displacement map");
    fvm_serialized_free(wire);
    write(context, map, 0, 0, 0xff808080);

    const FVM_Result drawn = fvm_movie_raster_draw(recording, &surface);
    if (drawn == FVM_OK)
    {
        const unsigned long hits = fvm_raster_cache_hits(context->raster_cache);
        expect(fvm_movie_raster_draw(recording, &surface) == FVM_OK && output[1] == 255 &&
            fvm_raster_cache_hits(context->raster_cache) == hits + 1, "reuse the result of the captured filter");
    }
    fvm_movie_raster_destroy(recording);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (drawn == FVM_UNSUPPORTED)
    {
        fvm_context_destroy(receiver);
        return;
    }
#endif
    expect(drawn == FVM_OK && output[1] == 255, "detached recording retains the original map");
    std::memset(output, 0, sizeof(output));
    const unsigned long hits = fvm_raster_cache_hits(context->raster_cache);
    expect(fvm_movieclip_render(context, clip, &surface) == FVM_OK && output[3] == 0 &&
        fvm_raster_cache_hits(context->raster_cache) == hits, "a changed live map invalidates the filtered layer");
    std::memset(output, 0, sizeof(output));
    expect(fvm_movieclip_render(receiver, restored.object, &surface) == FVM_OK && output[1] == 255,
        "restored clip owns an independent map");
    std::memset(output, 0, sizeof(output));
    const FVM_Affine zoom = {2, 0, 0, 2, 0, 0};
    expect(fvm_movieclip_render_view(receiver, restored.object, &surface, &zoom) == FVM_OK && output[1] == 255,
        "scale offsets with the stage viewport");
    std::memset(output, 0, sizeof(output));
    set_number(receiver, restored.object, "_xscale", 200);
    expect(fvm_movieclip_render(receiver, restored.object, &surface) == FVM_OK && output[3] == 0 && output[5] == 255,
        "retain device pixel offsets when the object itself is scaled");
    const FVM_Value empty = ref(instance(context, "Array"));
    expect(fvm_object_set(context, clip, "filters", &empty) == FVM_OK &&
        !property(context, clip, "cacheAsBitmap").boolean, "clear filters and restore the requested cache preference");
    FVM_Value preference;
    fvm_value_boolean(&preference, 1);
    expect(fvm_object_set(context, clip, "cacheAsBitmap", &preference) == FVM_OK &&
        property(context, clip, "cacheAsBitmap").boolean, "retain a script-requested cache preference");
    fvm_context_destroy(receiver);
}


/* EN: Check persistent reuse, mutation invalidation, and replay after deleting the VM owner.
 * RU: Проверить переиспользование, сброс при изменении и отрисовку после удаления владельца. */
void display_cache(FVM_Runtime *runtime)
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    FVM_Context *context = 0;
    expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK,
        "set up the isolated cache fixture");
    FVM_Object *source = bitmap(context, 2, 2, false, 0x00ff0000);
    FVM_Object *clip = instance(context, "MovieClip");
    const FVM_Value bitmap_args[] = {ref(source), num(1)};
    call(context, clip, "attachBitmap", 2, bitmap_args);
    FVM_Value enabled, disabled;
    fvm_value_boolean(&enabled, 1);
    fvm_value_boolean(&disabled, 0);
    expect(fvm_object_set(context, clip, "cacheAsBitmap", &enabled) == FVM_OK, "enable an explicit bitmap cache");

    unsigned char rgba[6 * 4 * 4] = {0};
    FVM_RasterSurface view = {rgba, 6, 4, 6 * 4};
    FVM_Object *oversized = instance(context, "MovieClip");
    const FVM_Value oversized_args[] = {ref(bitmap(context, 257, 257, false, 0x00010203)), num(1)};
    call(context, oversized, "attachBitmap", 2, oversized_args);
    expect(fvm_object_set(context, oversized, "cacheAsBitmap", &enabled) == FVM_OK &&
        fvm_movieclip_render(context, oversized, &view) == FVM_OK && rgba[0] == 1 && !context->raster_cache,
        "bypass optional capture before copying an oversized texture");
    std::memset(rgba, 0, sizeof(rgba));
    expect(fvm_movieclip_render(context, clip, &view) == FVM_OK && rgba[0] == 255 &&
        fvm_raster_cache_hits(context->raster_cache) == 0, "populate a new cache with the red bitmap");
    std::memset(rgba, 0, sizeof(rgba));
    expect(fvm_movieclip_render(context, clip, &view) == FVM_OK && rgba[0] == 255 &&
        fvm_raster_cache_hits(context->raster_cache) == 1, "reuse the raster from another capture");

    write(context, source, 0, 0, 0xff00ff00UL);
    std::memset(rgba, 0, sizeof(rgba));
    expect(fvm_movieclip_render(context, clip, &view) == FVM_OK && rgba[1] == 255 &&
        fvm_raster_cache_hits(context->raster_cache) == 1, "invalidate after mutating live BitmapData");
    set_number(context, clip, "_x", 1);
    std::memset(rgba, 0, sizeof(rgba));
    expect(fvm_movieclip_render(context, clip, &view) == FVM_OK && rgba[3] == 0 && rgba[5] == 255 &&
        fvm_raster_cache_hits(context->raster_cache) == 2, "reuse the moved raster at an integer offset");
    set_number(context, clip, "_xscale", 200);
    std::memset(rgba, 0, sizeof(rgba));
    expect(fvm_movieclip_render(context, clip, &view) == FVM_OK && rgba[5] == 255 &&
        fvm_raster_cache_hits(context->raster_cache) == 2, "rasterize a different projected scale");

    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    const FVM_RasterColor blue = {0, 0, 255, 255};
    FVM_MovieRaster *detached = 0;
    expect(fvm_movie_raster_capture(context, clip, &identity, 6, 4, blue, &detached) == FVM_OK,
        "capture an independent cache reference");
    expect(fvm_object_set(context, clip, "cacheAsBitmap", &disabled) == FVM_OK &&
        fvm_movieclip_render(context, clip, &view) == FVM_OK && fvm_raster_cache_hits(context->raster_cache) == 2,
        "bypass the reusable tile when the live instance clears the preference");
    FVM_RasterCache *retained = context->raster_cache;
    fvm_context_destroy(context);
    expect(fvm_movie_raster_draw(detached, &view) == FVM_OK && rgba[2] == 255 && rgba[5] == 255 &&
        fvm_raster_cache_hits(retained) == 3, "replay retained pixels over a new backdrop after context destruction");
    fvm_movie_raster_destroy(detached);
#else
    (void)runtime;
#endif
}


/* EN: Check reuse of the outer layer when the inner effect has no cache of its own.
 * RU: Проверить переиспользование внешнего слоя, когда у вложенного эффекта нет кэша. */
void nested_effect_cache()
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    const FVM_RasterColor red = {255, 0, 0, 255};
    const FVM_PathCommand square[] = {
        {FVM_PATH_MOVE, {1, 0, 0}, {1, 0, 0}}, {FVM_PATH_LINE, {5, 0, 0}, {1, 0, 0}},
        {FVM_PATH_LINE, {5, 0, 0}, {5, 0, 0}}, {FVM_PATH_LINE, {1, 0, 0}, {5, 0, 0}},
        {FVM_PATH_CLOSE, {0, 0, 0}, {0, 0, 0}}
    };
    FVM_Path *path = 0;
    expect(fvm_path_create(&path) == FVM_OK, "create a path for the nested layer");
    for (size_t i = 0; i < sizeof(square) / sizeof(*square); ++i)
    {
        expect(fvm_path_add(path, square + i) == FVM_OK, "record the nested layer's square");
    }
    FVM_RasterCache *cache = fvm_raster_cache_create(0);
    expect(cache != 0, "create a cache for the outer layer");
    unsigned char rgba[8 * 8 * 4] = {0}, original[sizeof(rgba)] = {0};
    FVM_RasterSurface surface = {rgba, 8, 8, 8 * 4};
    for (unsigned pass = 0; pass < 3; ++pass)
    {
        FVM_MovieRaster *root = fvm_movie_raster_create(8, 8, transparent), *outer = 0, *inner = 0;
        fvm_detail::vector<FVM_DisplayFilter> outer_filters, inner_filters;
        FVM_DisplayFilter blur;
        blur.kind = FVM_FILTER_BLUR;
        blur.blur_x = blur.blur_y = pass == 2 ? 5 : 2;
        blur.passes = 1;
        inner_filters.push_back(blur);
        expect(root && fvm_movie_raster_effect(root, FVM_BLEND_NORMAL, outer_filters, &outer, cache, false) == FVM_OK &&
            fvm_movie_raster_effect(outer, FVM_BLEND_NORMAL, inner_filters, &inner, 0, false) == FVM_OK &&
            fvm_movie_raster_path(inner, path, red, 0, 0, false) == FVM_OK, "record nested blur");
        expect(fvm_movie_raster_draw(root, &surface) == FVM_OK, "draw a nested filter recording");
        fvm_movie_raster_destroy(root);
        if (!pass)
        {
            std::memcpy(original, rgba, sizeof(rgba));
        }
        else
        {
            expect((std::memcmp(original, rgba, sizeof(rgba)) == 0) == (pass == 1) &&
                fvm_raster_cache_hits(cache) == 1, "reuse only when the nested filter settings match");
        }
    }
    fvm_raster_cache_release(cache);
    fvm_path_destroy(path);
#endif
}


/* EN: Compare a viewport render to the same part of a complete detached displacement layer.
 * RU: Сравнить отрисовку в окне с соответствующей частью полного слоя смещения. */
void display_viewport(FVM_Context *context)
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    FVM_Object *source = bitmap(context, 4, 4, false, 0);
    FVM_Object *map = bitmap(context, 4, 4, false, 0xff000080);
    for (unsigned y = 0; y < 4; ++y)
    {
        for (unsigned x = 0; x < 4; ++x)
        {
            write(context, source, x, y, 0xff000000UL | ((x + 1UL) * 32UL << 16) | ((y + 1UL) * 29UL << 8));
        }
    }

    FVM_Object *clip = instance(context, "MovieClip");
    const FVM_Value bitmap_args[] = {ref(source), num(1)};
    call(context, clip, "attachBitmap", 2, bitmap_args);
    FVM_Object *filter = warp(context, map, 4);
    set_number(context, filter, "componentY", 2);
    set_number(context, filter, "scaleY", 4);
    set_number(context, filter, "color", 0x3344ff);
    set_number(context, filter, "alpha", 1);
    FVM_Object *filters = instance(context, "Array");
    const FVM_Value displacement = ref(filter), list = ref(filters);
    const char *const modes[] = {"wrap", "clamp", "ignore", "color"};
    const FVM_Value shadow_options[] = {num(2), num(180), num(0x0000ff), num(1), num(0), num(0)};
    FVM_Object *shadow = instance(context, "flash.filters.DropShadowFilter", 6, shadow_options);

    const FVM_Affine full_view = {1, 0, 0, 1, 4, 4};
    const FVM_Affine small_view = {1, 0, 0, 1, -1, -1};
    for (unsigned i = 0; i < 5; ++i)
    {
        FVM_Value mode;
        const FVM_Value first = i < 4 ? displacement : ref(shadow);
        expect(fvm_value_string(&mode, modes[i % 4]) == FVM_OK &&
            fvm_object_set(context, filter, "mode", &mode) == FVM_OK &&
            fvm_object_set(context, filters, "0", &first) == FVM_OK, "choose viewport displacement mode and order");
        if (i == 4)
        {
            expect(fvm_object_set(context, filters, "1", &displacement) == FVM_OK, "place shadow before displacement");
        }
        expect(fvm_object_set(context, clip, "filters", &list) == FVM_OK, "assign viewport displacement filters");

        unsigned char full[12 * 12 * 4] = {0}, small[2 * 2 * 4] = {0};
        FVM_RasterSurface reference = {full, 12, 12, 12 * 4};
        FVM_RasterSurface viewport = {small, 2, 2, 2 * 4};
        expect(fvm_movieclip_render_view(context, clip, &reference, &full_view) == FVM_OK &&
            fvm_movieclip_render_view(context, clip, &viewport, &small_view) == FVM_OK, "render both viewport sizes");
        expect(std::memcmp(small, full + (5 * 12 + 5) * 4, 8) == 0 &&
            std::memcmp(small + 8, full + (6 * 12 + 5) * 4, 8) == 0, "sample beyond all four viewport edges");
        if (i < 4)
        {
            expect(small[12] == 32 && small[13] == 29 && small[15] == 255, "sample the offscreen top-left texel");
        }
    }

    FVM_Object *layer = instance(context, "MovieClip");
    const FVM_Value backdrop[] = {ref(bitmap(context, 4, 4, false, 0xffff0000)), num(1)};
    call(context, layer, "attachBitmap", 2, backdrop);
    FVM_Value name, layer_mode, alpha_mode;
    expect(fvm_value_string(&name, "mask") == FVM_OK && fvm_value_string(&layer_mode, "layer") == FVM_OK &&
        fvm_value_string(&alpha_mode, "alpha") == FVM_OK &&
        fvm_object_set(context, layer, "blendMode", &layer_mode) == FVM_OK, "isolate the Alpha blending backdrop");
    const FVM_Value child_args[] = {name, num(2)};
    const FVM_Value child_value = call(context, layer, "createEmptyMovieClip", 2, child_args);
    expect(child_value.type == FVM_VALUE_OBJECT && child_value.object, "create the Alpha operand");
    FVM_Object *child = child_value.object;
    const FVM_Value mask[] = {ref(bitmap(context, 2, 2, false, 0)), num(1)};
    call(context, child, "attachBitmap", 2, mask);
    set_number(context, child, "_x", 1);
    set_number(context, child, "_y", 1);
    FVM_Object *alpha_filters = instance(context, "Array");
    const FVM_Value alpha_array = ref(alpha_filters), neutral = ref(warp(context, map, 0));
    expect(fvm_object_set(context, alpha_filters, "0", &neutral) == FVM_OK &&
        fvm_object_set(context, child, "filters", &alpha_array) == FVM_OK &&
        fvm_object_set(context, child, "blendMode", &alpha_mode) == FVM_OK, "assign a compact filtered Alpha operand");
    unsigned char rgba[4 * 4 * 4] = {0};
    FVM_RasterSurface alpha_view = {rgba, 4, 4, 4 * 4};
    expect(fvm_movieclip_render(context, layer, &alpha_view) == FVM_OK && rgba[3] == 0 &&
        rgba[(4 + 1) * 4] == 255 && rgba[(4 + 1) * 4 + 3] == 255 && rgba[sizeof(rgba) - 1] == 0,
        "clear backdrop outside the filtered Alpha operand");
#else
    (void)context;
#endif
}
}


/* EN: Exercise both raster targets under the standard library. / RU: Проверить оба пути растеризации. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK,
        "initialize VM and standard library");
    bitmap_displacement(context);
    point_exception(context);
    bitmap_shade(context);
    display_capture(runtime, context);
    display_viewport(context);
    display_cache(runtime);
    nested_effect_cache();
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
