/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep a stable AS3 Stage for the context SWF with its native layout policy.
 * RU: Удерживать постоянный Stage фильма контекста с нативной политикой размещения.
 */
#include "stage.hpp"
#include "abc_ids.h"
#include "domain_resource.hpp"
#include "events.hpp"
#include "host_bindings.hpp"
#include "input_events.hpp"
#include "input_target.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "tab_navigation.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_quality.hpp"
#include "../standard/text_edit.hpp"
#include "../swf/frame_rate.h"
#include "flashvm/input.h"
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


/* EN: Test whether this Stage is still presenting the active context movie.
 * RU: Проверить, показывает ли данный Stage текущий фильм контекста. */
bool current_stage(FVM_Object &stage)
{
    return load_object(&stage, StageRoot) == stage.owner->swf_root;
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
FVM_Object *stage_document(FVM_Object &stage)
{
    return current_stage(stage) ? stage.owner->swf_root : 0;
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
    const FVM_Result result = fvm_object_create(context, &out);
    if (result == FVM_OK)
    {
        out->resource_kind = FVM_RESOURCE_AVM2_STAGE;
        out->indexed[StageRoot] = object(root);
        data->properties[StageKey] = object(out);
    }
    return result;
}


/* [GC:] EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result display_parent(FVM_Object &display, FVM_Object *&out, bool script)
{
    out = script ? observable_display_parent(&display) : parent(&display);
    return !out && display.owner->swf_root == &display ? main_stage(display.owner, true, out) : FVM_OK;
}


/* [GC:] EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result display_stage_link(FVM_Object &display, bool stage, FVM_Value &out)
{
    FVM_Context *context = display.owner;
    out = object(0);
    if (is_stage(context, object(&display)))
    {
        out = object(stage ? &display : 0);
        return FVM_OK;
    }
    FVM_Object *node = &display;
    for (unsigned int depth = 0; node && depth <= FVM_MOVIECLIP_ADVANCE_MAX_DEPTH; ++depth)
    {
        FVM_Object *data = 0;
        if (state(node, data) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (node == context->swf_root || (!stage && fvm_avm2_bound_domain(data)))
        {
            FVM_Result result = FVM_OK;
            if (stage)
            {
                result = main_stage(context, true, node);
            }
            out = object(node);
            return result;
        }
        node = observable_display_parent(node);
    }
    return node ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result read_stage(FVM_Object &stage, const FVM_Value &name, FVM_Value &out)
{
    FVM_Context *context = stage.owner;
    if (load_name(name, "stage") || load_name(name, "root"))
    {
        return display_stage_link(stage, load_name(name, "stage"), out);
    }
    if (load_name(name, "parent") || load_name(name, "scale9Grid"))
    {
        out = object(0);
        return FVM_OK;
    }
    if (load_name(name, "numChildren"))
    {
        out = number(current_stage(stage) ? 1 : 0);
        return FVM_OK;
    }
    if (!current_stage(stage))
    {
        return FVM_NOT_FOUND;
    }
    if (load_name(name, "quality"))
    {
        return fvm_movieclip_quality_read(context, false, &out);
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
    if (load_name(name, "tabEnabled") || load_name(name, "tabChildren"))
    {
        fvm_value_boolean(&out, load_name(name, "tabChildren"));
        return FVM_OK;
    }
    if (load_name(name, "frameRate"))
    {
        const unsigned int rate = context->swf_info.frame_rate_fixed8 ? context->swf_info.frame_rate_fixed8 :
            FVM_SWF_FALLBACK_RATE_FIXED8;
        out = number(static_cast<double>(rate) / FVM_SWF_RATE_SCALE);
        return FVM_OK;
    }
    if (load_name(name, "focus"))
    {
        FVM_Object *focus = 0;
        const FVM_Result result = input_focus(stage, focus);
        out = object(focus);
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


/* EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result write_stage(FVM_Object &stage, const FVM_Value &name, const FVM_Value &value,
                       FVM_ExecutionWorkScope &work, size_t available, unsigned int depth)
{
    FVM_Context *context = stage.owner;
    if (load_name(name, "scale9Grid"))
    {
        return raise_error(context, NativeIllegalOperationError, "Stage does not support a scaling grid",
            FVM_AVM2_DISPLAY_STAGE_UNIMPLEMENTED);
    }
    if (current_stage(stage) && load_name(name, "quality"))
    {
        FVM_Value quality = value;
        const FVM_Result converted = coerce(context, quality, StringType);
        if (converted != FVM_OK || quality.type == FVM_VALUE_NULL)
        {
            return converted;
        }
        const FVM_StageQuality previous = context->stage_quality;
        const FVM_Result result = fvm_movieclip_quality_write(context, false, quality);
        if (result == FVM_OK && context->stage_quality != previous)
        {
            context->stage_update_pending = true;
        }
        return result;
    }
    if (current_stage(stage) && load_name(name, "doubleClickEnabled"))
    {
        return write_input_property(stage, input_property(name), value);
    }
    if (FVM_Object *document = stage_document(stage))
    {
        if (load_name(name, "tabChildren"))
        {
            return write_tab_property(*document, "tabChildren", value);
        }
        if (load_name(name, "tabEnabled") || load_name(name, "tabIndex"))
        {
            return raise_error(context, NativeError, "The Stage class does not implement this property or method",
                FVM_AVM2_DISPLAY_STAGE_UNIMPLEMENTED);
        }
    }
    if (current_stage(stage) && load_name(name, "focus"))
    {
        FVM_Value focus = value;
        FVM_Result result = coerce(context, focus, InteractiveObjectType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (focus.type == FVM_VALUE_OBJECT && focus.object != &stage && !attached_to_stage(focus.object))
        {
            return raise_error(context, NativeArgumentError, "Focus target must be on Stage", FVM_AVM2_DISPLAY_NOT_CHILD);
        }
        FVM_Object *previous = 0;
        result = fvm_input_get_keyboard_focus(context, &previous);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *next = focus.type == FVM_VALUE_OBJECT ? focus.object : 0;
        FVM_ObjectRootScope old_root(context, previous), new_root(context, next);
        result = fvm_input_set_keyboard_focus(context, next);
        if (result == FVM_OK && previous != next)
        {
            result = fvm_textfield_focus_preview(context, fvm_movieclip_text_field(previous),
                                                 fvm_movieclip_text_field(next));
        }
        return result == FVM_OK ? focus_stage_event(context, previous, next, work, available, depth) : result;
    }
    if (current_stage(stage) && (load_name(name, "scaleMode") || load_name(name, "align") ||
                                 load_name(name, "showDefaultContextMenu")))
    {
        FVM_Value native;
        const FVM_Result result = fvm_get_global(context, "Stage", &native);
        if (result != FVM_OK || native.type != FVM_VALUE_OBJECT)
        {
            return result == FVM_OK ? FVM_NOT_FOUND : result;
        }
        return fvm_object_set(context, native.object, policy_property(name), &value);
    }
    return raise_error(context, NativeReferenceError, "Stage property is read-only", FVM_AVM2_READ_ONLY_ERROR);
}
}
