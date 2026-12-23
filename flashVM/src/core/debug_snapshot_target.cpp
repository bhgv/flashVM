/* Copyright (c) 2026 bhgv
 * EN: Expose the stopped action's display target to the copied Watch graph.
 * RU: Предоставить цель остановленного действия для копии графа Watch.
 */
#include "runtime.hpp"
#include "crash_internal.hpp"
#include "debug_snapshot.h"
#include "../avm1/display_property_ids.h"
#include "../standard/movieclip_state.hpp"


/* [GC:] EN: Borrow the already rooted clip. Watch copies its raw data at this
 * boundary. No property lookup, allocation, or user callback is involved.
 * RU: Заимствовать клип с удерживаемым корнем. Watch копирует данные на этой
 * границе без поиска свойств, выделения памяти и пользовательских вызовов. */
int fvm_debug_snapshot_target(FVM_Context *context, FVM_Value *out)
{
    if (!context || !out || !context->execution_mode.breakpoint_busy)
    {
        return 0;
    }
    FVM_Object *clip = context->avm1_target_clip;
    if (!clip)
    {
        clip = context->avm1_base_clip ? context->avm1_base_clip : context->swf_root;
    }
    if (!clip)
    {
        return 0;
    }
    fvm_value_undefined(out);
    out->type = FVM_VALUE_OBJECT;
    out->object = clip;
    return 1;
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_snapshot_receiver(FVM_Context *context, FVM_Value *out)
{
    if (!context || !out || !context->execution_mode.breakpoint_busy)
    {
        return 0;
    }
    const FVM_CrashActivation *frame = context->crash.active;
    if (frame && frame->embedded_source && frame->registers && frame->register_count)
    {
        *out = frame->registers[0];
        return 1;
    }
    if (context->script_this)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = context->script_this;
        return 1;
    }
    return fvm_debug_snapshot_target(context, out);
}


/* EN: Describe a native scalar without dispatching accessors or guest methods.
 * RU: Описать нативный скаляр без вызова геттеров и методов гостя. */
struct WatchClipProperty
{
    const char *as2; /* AVM1 spelling. */
    const char *as3; /* AVM2 spelling. */
    unsigned int id; /* Native AVM1 property ID. */
    double divisor; /* AVM2 conversion of an AVM1 percentage. */
};

static const WatchClipProperty watch_clip_properties[] = { /* Copied display values / копируемые свойства. */
    {"_rotation", "rotation", FVM_AVM1_PROPERTY_ROTATION, 1},
    {"_x", "x", FVM_AVM1_PROPERTY_X, 1},
    {"_y", "y", FVM_AVM1_PROPERTY_Y, 1},
    {"_xscale", "scaleX", FVM_AVM1_PROPERTY_XSCALE, 100},
    {"_yscale", "scaleY", FVM_AVM1_PROPERTY_YSCALE, 100},
    {"_alpha", "alpha", FVM_AVM1_PROPERTY_ALPHA, 100},
    {"_visible", "visible", FVM_AVM1_PROPERTY_VISIBLE, 1},
    {"_currentframe", "currentFrame", FVM_AVM1_PROPERTY_CURRENT_FRAME, 1},
    {"_totalframes", "totalFrames", FVM_AVM1_PROPERTY_TOTAL_FRAMES, 1}
};


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
size_t fvm_debug_snapshot_clip_field_count(FVM_Context *context, FVM_Object *object)
{
    return object && object->owner == context && object->resource_kind == FVM_RESOURCE_MOVIECLIP ?
        sizeof(watch_clip_properties) / sizeof(*watch_clip_properties) : 0;
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_snapshot_clip_field(FVM_Context *context, FVM_Object *object, size_t index,
    const char **name, FVM_Value *out)
{
    if (index >= fvm_debug_snapshot_clip_field_count(context, object))
    {
        return 0;
    }
    const FVM_CrashActivation *frame = context->crash.active;
    const bool as3 = frame && frame->embedded_source;
    const WatchClipProperty &property = watch_clip_properties[index];
    if (fvm_movieclip_get_action_property(context, object, property.id, out) != FVM_OK)
    {
        return 0;
    }
    *name = as3 ? property.as3 : property.as2;
    if (as3 && out->type == FVM_VALUE_NUMBER)
    {
        if (property.id == FVM_AVM1_PROPERTY_VISIBLE)
        {
            fvm_value_boolean(out, out->number != 0);
        }
        else
        {
            out->number /= property.divisor;
        }
    }
    return 1;
}


/* EN/RU: See debug_snapshot.h. / См. debug_snapshot.h. */
int fvm_debug_snapshot_return(FVM_Context *context, FVM_Value *out)
{
    if (!context || !out || !context->execution_mode.breakpoint_return)
    {
        return 0;
    }
    *out = *context->execution_mode.breakpoint_return;
    return 1;
}
