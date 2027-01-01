/* Copyright (c) 2027 bhgv
 * EN: Construct clips, attach bitmaps and bind native methods.
 * RU: Создавать клипы, присоединять растры и связывать нативные методы.
 */


/* Compute and return constructor. */
FVM_Result constructor(FVM_Context *c, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *ud)
{

    /* Initialization / Инициализация локального состояния. */
    FVM_Value proto;
    FVM_Result r = fvm_object_get(c, (FVM_Object *)ud, "prototype", &proto);
    if (r != FVM_OK)
    {
        return r;
    }
    if (proto.type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *o = 0;
    r = make(c, "", FVM_MOVIECLIP_DEFAULT_FRAMES, proto.object, &o);
    if (r == FVM_OK)
    {
        *out = object(o);
    }
    return r;
}


/* [GC:] Attach a live bitmap as a hidden static display node at the requested signed depth. */
FVM_Result
attach_bitmap(FVM_Context *c, FVM_Object *parent_clip, unsigned n, const FVM_Value *args_in, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (n < 2 || args_in[0].type != FVM_VALUE_OBJECT || !args_in[0].object || args_in[0].object->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Keep the texture, parent and unpublished node alive across coercions and allocations.
     */
    FVM_NativeCallGuard guard(c);
    double depth = 0;
    FVM_Result r = args(c, n, args_in, 1, 0, depth);
    if (r != FVM_OK)
    {
        return r;
    }
    if (depth < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH || depth != std::floor(depth))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned snapping = 0;
    if (n > 2 && args_in[2].type != FVM_VALUE_UNDEFINED)
    {
        FVM_Value mode;
        r = fvm_value_to_string(c, args_in + 2, &mode);
        if (r != FVM_OK)
        {
            return r;
        }
        size_t length = fvm_string_size(mode);
        if (length == 6 && !std::memcmp(mode.string, "always", 6))
        {
            snapping = 1;
        }
        else if (length == 5 && !std::memcmp(mode.string, "never", 5))
        {
            snapping = 2;
        }
        else if (!(length == 4 && !std::memcmp(mode.string, "auto", 4)))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    /* [GC:] Resolve the texture after user-controlled option/depth coercions can dispose it. */
    FVM_BitmapState *pixels = fvm_bitmap_paint_source(args_in[0].object);
    if (!pixels || pixels->disposed)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned width = pixels->width, height = pixels->height;
    bool smoothing = n > 3 && shape_flag(args_in[3]);
    /* [GC:] The unpublished static node inherits the parent's transported MovieClip prototype. */
    FVM_Object *node = 0;
    r = make(c, "", 1, parent_clip->prototype, &node);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] The node owns its private state even before the parent's child table adopts it. */
    FVM_Object *data = node->resource_result.object;
    data->properties.set("static_art", number(1));
    data->properties.set("bitmap_attachment", number(snapping));
    data->properties.set("playing", number(0));
    FVM_Value fill_args[4];
    /* [GC:] Supply the same managed source instance rather than copying its pixel allocation. */
    fill_args[0] = args_in[0];
    fvm_value_undefined(fill_args + 1);
    fvm_value_boolean(fill_args + 2, 0);
    fvm_value_boolean(fill_args + 3, smoothing);
    FVM_Value result;
    r = fvm_movieclip_bitmap_begin(c, node, 4, fill_args, &result, 0);
    if (r != FVM_OK)
    {
        return r;
    }
    const double vertices[] = {0, 0, (double)width, 0, (double)width, (double)height, 0, (double)height, 0, 0};
    for (unsigned i = 0; i < 10; i += 2)
    {
        FVM_Value vertex[2];
        fvm_value_number(vertex, vertices[i]);
        fvm_value_number(vertex + 1, vertices[i + 1]);
        r = drawing(c, node, 2, vertex, &result, i ? FVM_PATH_LINE : FVM_PATH_MOVE);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    r = end_fill(c, node, 0, 0, &result, 0);
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Publish only the fully constructed hidden node, replacing the old depth atomically. */
    return publish_child(c, parent_clip, node, "", (long)depth);
}


#include "movieclip_snapshot.inc"
#include "movieclip_host_layers.inc"

/* Define Method struct and its representation. */
struct Method
{
    const char *name;
    FVM_NativeFunction callback;
};

const Method methods[] = {{"toString", clip_string},
                          {"getDepth", get_depth},
                          {"getNextHighestDepth", next_depth},
                          {"getInstanceAtDepth", at_depth},
                          {"createEmptyMovieClip", create_child},
                          {"removeMovieClip", remove},
                          {"swapDepths", swap_depths},
                          {"localToGlobal", fvm_movieclip_local_global},
                          {"globalToLocal", fvm_movieclip_global_local},
                          {"play", play},
                          {"stop", stop},
                          {"gotoAndPlay", goto_play},
                          {"gotoAndStop", goto_stop},
                          {"nextFrame", next},
                          {"prevFrame", previous},
                          {"beginFill", fill},
                          {"endFill", end_fill},
                          {"lineStyle", line_style},
                          {"moveTo", move_to},
                          {"lineTo", line_to},
                          {"curveTo", curve_to},
                          {"clear", clear},
                          {"getBounds", bounds_method},
                          {"getRect", rect_method},
                          {"hitTest", hit},
                          {"attachMovie", attach_movie},
                          {"duplicateMovieClip", duplicate_movie},
                          {"beginGradientFill", fvm_movieclip_gradient_begin},
                          {"beginBitmapFill", fvm_movieclip_bitmap_begin},
                          {"attachBitmap", attach_bitmap},
                          {"startDrag", fvm_movieclip_start_drag},
                          {"stopDrag", fvm_movieclip_stop_drag},
                          {"getBytesLoaded", fvm_movieclip_bytes_loaded},
                          {"getBytesTotal", fvm_movieclip_bytes_total},
                          {"getSWFVersion", fvm_movieclip_swf_version},
                          {"lineGradientStyle", fvm_movieclip_line_gradient_begin},
                          {"createTextField", create_text_field},
                          {"getChildDepthAtPoint", pick_child_depth},
                          {"getTextScalarAtPoint", pick_text_scalar},
                          {"snapshotBitmap", snapshot_bitmap},
                          {"cubicCurveTo", cubic_curve_to},
                          {"setMask", fvm_movieclip_set_mask}};
