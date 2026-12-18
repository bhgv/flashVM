/* Copyright (c) 2026 bhgv
 * [GC:] EN: Map host text and composition to Player 9 events on their actual targets.
 * RU: Доставлять текст и композицию хоста действительным получателям Player 9.
 */
#include "input_text.hpp"
#include "graphics.hpp"
#include "library_host.hpp"
#include "loader_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/stage_update.hpp"

namespace fvm_avm2
{
namespace
{

/* [GC:] EN: Build a fresh event only if its rooted delivery path has listeners.
 * RU: Создать новое событие только для пути доставки со слушателями. */
FVM_Result deliver(FVM_Object &target, const char *type, GlobalNative klass, unsigned int flags,
                   const FVM_Value *text, bool &allowed)
{
    FVM_Context *context = target.owner;
    FVM_ObjectRootScope retained(context, &target);
    FVM_ExecutionWorkScope work(context);
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope roots(context, path);
    FVM_Value name;
    fvm_value_string(&name, type);
    FVM_Result result = capture_event_path(target, path, work);
    if (result != FVM_OK || !event_path_listens(target, name, path))
    {
        return result;
    }
    FVM_Object *event = 0;
    result = new_event(context, name, LoadUnknown, flags, event);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope event_root(context, event);
    fvm_value_number(&event->indexed[EventClass], klass);
    if (text)
    {
        event->indexed[EventText] = *text;
    }
    FVM_StageUpdateEventScope stage(context, true);
    result = deliver_event_path(target, *event, path, work);
    allowed = !(event_flags(*event) & FVM_AVM2_EVENT_CANCELLED);
    return result;
}
}


/* [GC:] EN/RU: See input_text.hpp. / См. input_text.hpp. */
FVM_Result ime_composition_event(FVM_Context *context, const FVM_Value &reading)
{
    FVM_Object *ime = ime_dispatcher(context);
    bool allowed = true;
    return ime ? deliver(*ime, "imeComposition", NativeIMEEvent, 0, &reading, allowed) : FVM_OK;
}


/* [GC:] EN/RU: See input_text.hpp. / См. input_text.hpp. */
FVM_Result text_input_event(FVM_Object &target, const FVM_Value &text, bool &allowed)
{
    allowed = true;
    return display_role(&target) == NativeTextField ? deliver(target, "textInput", NativeTextEvent,
        FVM_AVM2_EVENT_BUBBLES | FVM_AVM2_EVENT_CANCELABLE, &text, allowed) : FVM_OK;
}


/* [GC:] EN/RU: See input_text.hpp. / См. input_text.hpp. */
FVM_Result text_change_event(FVM_Object &target)
{
    bool allowed = true;
    return display_role(&target) == NativeTextField ?
        deliver(target, "change", NativeEvent, FVM_AVM2_EVENT_BUBBLES, 0, allowed) : FVM_OK;
}
}
