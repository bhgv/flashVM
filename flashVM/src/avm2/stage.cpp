/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep a stable AS3 Stage for the context SWF with its native layout policy.
 * RU: Удерживать постоянный Stage фильма контекста с нативной политикой размещения.
 */
#include "stage.hpp"
#include "caller_api_level.hpp"
#include "stage_fullscreen.hpp"
#include "stage_video_objects.hpp"
#include "stage3d_objects.hpp"
#include "display_spatial.hpp"
#include "../core/keyboard_state.hpp"
#include "abc_ids.h"
#include "domain_resource.hpp"
#include "events.hpp"
#include "frame_subscriptions.hpp"
#include "host_bindings.hpp"
#include "input_events.hpp"
#include "input_target.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "tab_navigation.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_quality.hpp"
#include "../standard/connection/connections.hpp"
#include "../standard/movieclip_order.hpp"
#include "../standard/movieclip_scene.hpp"
#include "../standard/text_edit.hpp"
#include "flashvm/movieclip.h"
#include "../swf/frame_rate.h"
#include "flashvm/input.h"
#include "flashvm/stage.h"
#include <new>

namespace fvm_avm2
{


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Result stage_resize_event(FVM_Context *context)
{
    try
    {
        FVM_Object *stage = 0;
        const FVM_Result found = main_stage(context, false, stage);
        if (found != FVM_OK || !stage)
        {
            return found;
        }
        FVM_ObjectRootScope root(context, stage);
        FVM_ExecutionWorkScope work(context);
        return dispatch_native_event(*stage, Resize, work);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


namespace
{
using namespace fvm_movieclip_storage;

const char StageKey[] = "avm2_stage"; /* Private edge from the root to its Stage. */
const unsigned long StageRoot = 0;    /* Private Stage edge back to the presented root. */
const unsigned long StageRenderPending = 1; /* Coalesced request on this stage only. */
/* EN: Index 2 holds reported availability; slots 3..6 hold StageVideo handles.
 * RU: Индекс 2 хранит доступность, 3..6 — объекты StageVideo. */
const char *const RestrictedSetters[] = {
    "accessibilityImplementation", "accessibilityProperties", "alpha", "blendMode", "cacheAsBitmap",
    "contextMenu", "filters", "focusRect", "height", "mask", "mouseEnabled", "name", "opaqueBackground",
    "rotation", "scale9Grid", "scaleX", "scaleY", "scrollRect", "tabEnabled", "tabIndex", "transform",
    "visible", "width", "x", "y"
}; /* Inherited Player 9 properties whose Stage setters reject assignment. */


/* EN: Test whether this Stage is still presenting the active context movie.
 * RU: Проверить, показывает ли данный Stage текущий фильм контекста. */
bool current_stage(FVM_Object &stage)
{
    return load_object(&stage, StageRoot) == stage.owner->swf_root;
}


/* [GC:] EN: Borrow focus and verify the source of the rooted caller, without changing focus.
 * RU: Заимствовать цель фокуса и сверить источник удерживаемого вызывающего фильма. */
FVM_Result focus_visible(FVM_Object &stage, FVM_Object *caller, FVM_Object *&focus, bool &visible)
{
    FVM_Context *context = stage.owner;
    focus = 0;
    const FVM_Result result = current_stage(stage) ? fvm_stage_focus_get(context, &focus) : FVM_OK;
    visible = !focus || fvm_connections::same_origin(fvm_connections::origin(context, caller),
                                                      fvm_connections::origin(context, focus));
    return result;
}


/* EN: Translate the AVM2 names whose values share the host Stage policy.
 * RU: Перевести имена AVM2, значения которых относятся к общей политике Stage. */
const char *policy_property(const FVM_Value &name)
{
    if (load_name(name, "stageWidth"))
    {
        return "width";
    }
    if (load_name(name, "stageHeight"))
    {
        return "height";
    }
    if (load_name(name, "scaleMode"))
    {
        return "scaleMode";
    }
    if (load_name(name, "align"))
    {
        return "align";
    }
    return load_name(name, "showDefaultContextMenu") ? "showMenu" : 0;
}
}


/* EN/RU: See stage.hpp. / См. stage.hpp. */
bool is_stage(FVM_Context *context, const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == context &&
        value.object->resource_kind == FVM_RESOURCE_AVM2_STAGE;
}


/* EN/RU: See stage.hpp. / См. stage.hpp. */
bool stage_scale_property(FVM_Object *clip, const FVM_Value &name, unsigned int version)
{
    return clip && clip->resource_kind == FVM_RESOURCE_AVM2_STAGE && current_stage(*clip) &&
        ((load_name(name, "contentsScaleFactor") && caller_api_at_least(clip->owner, FVM_AVM2_API_FP11_4, version)) ||
         (load_name(name, "browserZoomFactor") && caller_api_at_least(clip->owner, FVM_AVM2_API_FP15, version)));
}


/* EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Object *stage_document(FVM_Object &stage)
{
    return current_stage(stage) ? stage.owner->swf_root : 0;
}


/* [GC:] EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Object *presented_scene(FVM_Context *context, FVM_Object *clip)
{
    FVM_Object *data = 0, *stage = 0;
    return clip == context->swf_root && state(clip, data) == FVM_OK &&
        private_object(data, StageKey, stage) == FVM_OK ? stage : clip;
}


/* [GC:] EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result main_stage(FVM_Context *context, bool create, FVM_Object *&out)
{
    out = 0;
    FVM_Object *root = context->swf_root;
    FVM_Object *data = 0;
    if (state(root, data) != FVM_OK)
    {
        return FVM_OK;
    }
    if (private_object(data, StageKey, out) == FVM_OK || !create)
    {
        return FVM_OK;
    }
    FVM_Object *stage = 0;
    FVM_Result result = fvm_movieclip_create(context, "", 1, &stage);
    FVM_ObjectRootScope retained(context, stage);
    FVM_Object *children = 0;
    if (result == FVM_OK)
    {
        result = fvm_movieclip_scene_children(stage, &children);
    }
    if (result != FVM_OK)
    {
        return result;
    }

    /* [GC:] Publish the reciprocal edges with the initial display-list attachment.
     * RU: Опубликовать встречные ссылки вместе с размещением документа. */
    try
    {
        stage->resource_kind = FVM_RESOURCE_AVM2_STAGE;
        stage->indexed[StageRoot] = object(root);
        fvm_value_boolean(&stage->indexed[StageRenderPending], false);
        data->properties[StageKey] = object(stage);
        FVM_ExecutionWorkScope work(context, false);
        fvm_scene_order::Order order;
        result = fvm_scene_order::attach(*stage, *children, *root, order, 0, work);
        if (result == FVM_OK)
        {
            out = stage;
            return FVM_OK;
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    data->properties.erase(StageKey);
    return result;
}


/* EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result invalidate_stage(FVM_Object &stage)
{
    if (!stage_document(stage))
    {
        return FVM_OK;
    }
    fvm_value_boolean(&stage.indexed[StageRenderPending], true);
    return fvm_stage_request_update(stage.owner);
}


/* [GC:] EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result stage_render_event(FVM_Context *context)
{
    FVM_Object *stage = 0;
    FVM_Result result = main_stage(context, false, stage);
    if (result != FVM_OK || !stage)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, stage);
    FVM_ExecutionWorkScope work(context);
    result = fullscreen_event(*stage, work);
    if (result != FVM_OK)
    {
        return result;
    }
    result = stage_video_availability_event(*stage);
    if (result != FVM_OK || !stage_document(*stage))
    {
        return result;
    }
    result = stage_video_render_state_events(*stage);
    if (result != FVM_OK || !stage_document(*stage))
    {
        return result;
    }
    result = stage3d_render_event(*stage);
    if (result != FVM_OK || !stage_document(*stage))
    {
        return result;
    }
    result = stage3d_atf_render_event(*stage);
    if (result != FVM_OK || !stage_document(*stage))
    {
        return result;
    }
    Slots::iterator pending = stage->indexed.find(StageRenderPending);
    if (pending == stage->indexed.end() || !pending->second.boolean)
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_Value> receivers;
    FVM_ValueVectorRootScope retained(context, receivers);
    result = collect_frame_subscribers(*context, StageRender, 0, receivers, work);
    if (result == FVM_OK)
    {
        fvm_value_boolean(&pending->second, false);
        for (size_t i = receivers.size(); result == FVM_OK && i > 0; --i)
        {
            result = dispatch_native_event(*receivers[i - 1].object, StageRender, work);
        }
    }
    return result;
}


/* [GC:] EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result display_parent(FVM_Object &display, FVM_Object *&out, bool script)
{
    out = script ? observable_display_parent(&display) : parent(&display);
    return !out && display.owner->swf_root == &display && presented_scene(display.owner, &display) == &display ?
        main_stage(display.owner, true, out) : FVM_OK;
}


/* [GC:] EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result display_stage_link(FVM_Object &display, bool stage, FVM_Value &out)
{
    FVM_Context *context = display.owner;
    out = object(0);
    if (is_stage(context, object(&display)))
    {
        out = object(&display);
        return FVM_OK;
    }
    FVM_Object *node = &display;
    for (unsigned int depth = 0; node && depth <= FVM_MOVIECLIP_ADVANCE_MAX_DEPTH; ++depth)
    {
        if (is_stage(context, object(node)))
        {
            out = object(stage && current_stage(*node) ? node : 0);
            return FVM_OK;
        }
        FVM_Object *data = 0;
        if (state(node, data) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!stage && (node == context->swf_root || fvm_avm2_bound_domain(data)))
        {
            out = object(node);
            return FVM_OK;
        }
        if (stage && node == context->swf_root && presented_scene(context, node) == node)
        {
            const FVM_Result result = main_stage(context, true, node);
            out = object(node);
            return result;
        }
        node = observable_display_parent(node);
    }
    return node ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result read_stage(FVM_Object &stage, FVM_Object *caller, const FVM_Value &name, FVM_Value &out)
{
    FVM_Context *context = stage.owner;
    if (load_name(name, "stage") || load_name(name, "root"))
    {
        return display_stage_link(stage, load_name(name, "stage"), out);
    }
    if (load_name(name, "parent") || load_name(name, "scale9Grid") || load_name(name, "name"))
    {
        out = object(0);
        return FVM_OK;
    }
    if (load_name(name, "numChildren"))
    {
        FVM_Object *children = 0;
        const FVM_Result result = fvm_movieclip_scene_children(&stage, &children);
        if (result == FVM_OK)
        {
            out = number(current_stage(stage) ? static_cast<double>(children->indexed.size()) : 0);
        }
        return result;
    }
    if (!current_stage(stage))
    {
        return FVM_NOT_FOUND;
    }
    if (stage_scale_property(&stage, name, 0))
    {
        out = number(load_name(name, "contentsScaleFactor") ? context->stage3d_host.density : context->stage3d_host.zoom);
        return FVM_OK;
    }
    if (load_name(name, "stage3Ds") && stage3d_visible(stage, caller))
    {
        return read_stage3ds(stage, caller, out);
    }
    if (load_name(name, "stageVideos") && stage_video_visible(stage, caller))
    {
        return read_stage_videos(stage, caller, out);
    }
    const FVM_Result fullscreen = read_fullscreen(stage, caller, name, out);
    if (fullscreen != FVM_NOT_FOUND)
    {
        return fullscreen;
    }
    if (load_name(name, "quality"))
    {
        return fvm_movieclip_quality_read(context, false, &out);
    }
    if (load_name(name, "stageFocusRect"))
    {
        fvm_value_boolean(&out, context->avm1_stage_focus_rect);
        return FVM_OK;
    }
    if (load_name(name, "doubleClickEnabled"))
    {
        fvm_value_boolean(&out, double_click_enabled(stage));
        return FVM_OK;
    }
    if (load_name(name, "tabIndex"))
    {
        out = number(-1);
        return FVM_OK;
    }
    if (load_name(name, "tabChildren"))
    {
        return read_tab_property(stage, "tabChildren", out);
    }
    if (load_name(name, "tabEnabled"))
    {
        fvm_value_boolean(&out, 0);
        return FVM_OK;
    }
    if (load_name(name, "frameRate"))
    {
        double rate = 0;
        const FVM_Result result = fvm_stage_get_frame_rate(context, &rate);
        if (result == FVM_OK)
        {
            out = number(rate);
        }
        return result;
    }
    if (load_name(name, "focus"))
    {
        FVM_Object *focus = 0;
        bool visible = false;
        const FVM_Result result = focus_visible(stage, caller, focus, visible);
        out = object(visible ? focus : 0);
        return result;
    }
    if (load_name(name, "mouseX") || load_name(name, "mouseY"))
    {
        double x = 0, y = 0;
        const FVM_Result result = fvm_input_get_pointer(context, &x, &y);
        out = number(load_name(name, "mouseX") ? x : y);
        return result;
    }
    const char *property = policy_property(name);
    FVM_Value native;
    if (!property)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result result = fvm_get_global(context, "Stage", &native);
    return result == FVM_OK && native.type == FVM_VALUE_OBJECT ?
        fvm_object_get(context, native.object, property, &out) : FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result stage_focus_inaccessible(FVM_Object &stage, FVM_Object *caller, FVM_Value &out)
{
    FVM_Object *focus = 0;
    bool visible = false;
    const FVM_Result result = focus_visible(stage, caller, focus, visible);
    if (result == FVM_OK)
    {
        fvm_value_boolean(&out, !visible);
    }
    return result;
}


#include "stage_policy_write.inc"
}
