/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep an AS3 Bitmap node attached to live pixels through the shared bitmap painter.
 * RU: Связать узел Bitmap AS3 с живыми пикселями через общий растеризатор.
 */
#include "bitmap.hpp"
#include "activation.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/bitmap_fill.hpp"
#include "../standard/bitmap_state.hpp"
#include "../standard/movieclip_construction.hpp"
#include "flashvm/stage.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const char SourceKey[] = "avm2_bitmap_data"; /* [GC:] Managed BitmapData edge owned by the display node. */
const char SmoothKey[] = "avm2_bitmap_smoothing"; /* Sampling switch retained even while source is empty. */
const char SnapKey[] = "bitmap_attachment"; /* Native renderer's snapping selector. */
const unsigned int BitmapError = 2015; /* Invalid/disposed bitmap data. */
const unsigned int SnappingError = 2008; /* Invalid enumeration string. */


/* EN: Match the numeric snapping modes understood by the native bitmap painter.
 * RU: Сопоставить числовые режимы привязки, используемые нативным растеризатором. */
enum Snapping
{
    AutoSnap,   /* Snap an unscaled axis-aligned image. */
    AlwaysSnap, /* Snap translations for all supported transforms. */
    NeverSnap   /* Preserve the world translation. */
};

const char *const Snaps[] = {"auto", "always", "never"}; /* Public names indexed by Snapping. */


/* EN: Resolve a counted pixelSnapping name into the renderer's numeric mode.
 * RU: Разрешить имя pixelSnapping с длиной в числовой режим растеризатора. */
FVM_Result snapping(FVM_Context *context, const FVM_Value &value, unsigned int &out)
{
    for (unsigned int i = AutoSnap; i <= NeverSnap; ++i)
    {
        if (load_name(value, Snaps[i]))
        {
            out = i;
            return FVM_OK;
        }
    }
    return raise_error(context, NativeArgumentError, "Invalid Bitmap pixelSnapping", SnappingError);
}


/* [GC:] EN: Prepare a full bitmap path retaining source. The enclosing native
 * guard keeps the staged objects alive until the caller adopts their paths.
 * RU: Подготовить контур изображения, удерживающий source. Внешний нативный
 * барьер удерживает временные объекты до принятия контуров вызывающей стороной. */
FVM_Result make_paths(FVM_Object &clip, FVM_Object &data, const FVM_Value &source, bool smooth, FVM_Object *&paths)
{
    FVM_Context *context = clip.owner;
    const FVM_BitmapState *pixels = source.type == FVM_VALUE_OBJECT ? fvm_bitmap_pixels(source.object) : 0;
    if (!pixels || pixels->disposed)
    {
        return fvm_object_create(context, &paths);
    }
    FVM_Object *library = 0, *drawing = 0, *draw_state = 0;
    FVM_Result result = private_object(&data, "library", library);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_create_symbol(context, library, 0, &drawing);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value fill[4], ignored, rectangle;
    fill[0] = source;
    fvm_value_undefined(fill + 1);
    fvm_value_boolean(fill + 2, 0);
    fvm_value_boolean(fill + 3, smooth);
    const FVM_Value box[] = {number(0), number(0), number(pixels->width), number(pixels->height)};
    result = fvm_movieclip_bitmap_begin(context, drawing, 4, fill, &ignored, 0);
    if (result == FVM_OK)
    {
        fvm_value_string(&rectangle, "drawRect");
        result = draw_graphics_shape(*drawing, rectangle, box, ignored);
    }
    if (result == FVM_OK)
    {
        result = call_native_pen(*drawing, "endFill", 0, 0, ignored);
    }
    if (result == FVM_OK)
    {
        result = state(drawing, draw_state);
    }
    return result == FVM_OK ? private_object(draw_state, "paths", paths) : result;
}


/* [GC:] EN: Atomically publish source and style. Rebuild only the retained
 * geometry when source or smooth changes. No pixel copy occurs.
 * RU: Атомарно опубликовать источник и стиль. Менять только сохранённый
 * контур при смене source или smooth. Пиксели остаются в своём буфере. */
FVM_Result set_style(FVM_Object &clip, FVM_Object &data, const FVM_Value &source, unsigned int snap, bool smooth,
                     bool rebuild)
{
    FVM_Context *context = clip.owner;
    FVM_NativeCallGuard guard(context);
    Properties next = data.properties;
    if (rebuild)
    {
        FVM_Object *paths = 0;
        const FVM_Result result = make_paths(clip, data, source, smooth, paths);
        if (result != FVM_OK)
        {
            return result;
        }
        next["paths"] = object(paths);
    }
    next[SourceKey] = source;
    next[SnapKey] = number(snap);
    fvm_value_boolean(&next[SmoothKey], smooth);
    data.properties.swap(next);
    return fvm_stage_request_update(context);
}


/* EN: Validate a converted source without running getters.
 * RU: Проверить приведённый источник без вызова геттеров. */
FVM_Result source_status(FVM_Context *context, const FVM_Value &source)
{
    const FVM_BitmapState *pixels = source.type == FVM_VALUE_OBJECT ? fvm_bitmap_pixels(source.object) : 0;
    return source.type == FVM_VALUE_NULL || (pixels && !pixels->disposed) ? FVM_OK :
        raise_error(context, NativeArgumentError, "Invalid Bitmap source", BitmapError);
}
}


/* EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
bool bitmap_display_property(const FVM_Value &name)
{
    return load_name(name, "bitmapData") || load_name(name, "pixelSnapping") || load_name(name, "smoothing");
}


/* EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result read_bitmap_display(FVM_Object &clip, const FVM_Value &name, FVM_Value &out)
{
    FVM_Object *data = 0;
    if (state(&clip, data) != FVM_OK || !display_matches(&clip, BitmapType))
    {
        return FVM_NOT_FOUND;
    }
    if (load_name(name, "bitmapData"))
    {
        return field(data, SourceKey, out);
    }
    if (load_name(name, "smoothing"))
    {
        return field(data, SmoothKey, out);
    }
    FVM_Value mode;
    if (load_name(name, "pixelSnapping") && field(data, SnapKey, mode) == FVM_OK)
    {
        return fvm_value_string(&out, Snaps[static_cast<unsigned int>(mode.number)]);
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result read_pixel_snapping(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    const char *const constants[] = {"AUTO", "ALWAYS", "NEVER"};
    for (unsigned int i = AutoSnap; i <= NeverSnap; ++i)
    {
        if (load_name(name, constants[i]))
        {
            return fvm_native_result(context, fvm_value_string(&out, Snaps[i]), &out);
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result new_bitmap_display(Script &script, const FVM_Value *args, FVM_Value &out)
{
    return new_bitmap_display(script.context, script.movie.library, args, out);
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result new_bitmap_display(FVM_Context *context, FVM_Object *library, const FVM_Value *args, FVM_Value &out)
{
    unsigned int snap = AutoSnap;
    FVM_Result result = snapping(context, args[1], snap);
    if (result == FVM_OK)
    {
        result = source_status(context, args[0]);
    }
    FVM_Object *node = 0;
    if (result == FVM_OK)
    {
        result = fvm_movieclip_create_symbol(context, library, 0, &node);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, node);
    mark_display(node, NativeBitmap);
    FVM_Object *data = node->resource_result.object;
    data->properties["static_art"] = number(1);
    data->properties["playing"] = number(FVM_MOVIECLIP_PLAYBACK_STOPPED);
    result = set_style(*node, *data, args[0], snap, args[2].boolean != 0, args[0].type != FVM_VALUE_NULL);
    if (result == FVM_OK)
    {
        out = object(node);
    }
    return result;
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result write_bitmap_display(FVM_Object &clip, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Object *data = 0;
    FVM_Value source, smoothing;
    unsigned long mode = 0;
    if (state(&clip, data) != FVM_OK || field(data, SourceKey, source) != FVM_OK ||
        field(data, SmoothKey, smoothing) != FVM_OK || integer_field(data, SnapKey, NeverSnap, mode) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int snap = static_cast<unsigned int>(mode);
    bool smooth = smoothing.boolean != 0;
    bool rebuild = false;
    if (load_name(name, "bitmapData"))
    {
        const FVM_Result result = source_status(clip.owner, value);
        if (result != FVM_OK)
        {
            return result;
        }
        rebuild = source.object != value.object;
        source = value;
    }
    else if (load_name(name, "smoothing"))
    {
        smooth = value.boolean != 0;
        rebuild = smooth != (smoothing.boolean != 0);
    }
    else
    {
        const FVM_Result result = snapping(clip.owner, value, snap);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return rebuild || snap != mode ? set_style(clip, *data, source, snap, smooth, rebuild) : FVM_OK;
}
}
