/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish host transitions as typed AS3 events on the active scene path.
 * RU: Доставлять изменения ввода хоста как типизированные события по пути активной сцены.
 */
#include "input_events.hpp"
#include "input_delivery.hpp"
#include "input_event_fields.hpp"
#include "input_target.hpp"
#include "stage_pointer_input.h"
#include "domain_resource.hpp"
#include "builtin_version.hpp"
#include "stage.hpp"
#include "stage_fullscreen.hpp"
#include "player9_input_scope.hpp"
#include "simple_button.hpp"
#include "text_field.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/timer.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/stage_update.hpp"
#include "../standard/text_edit.hpp"
#include "../standard/movieclip_button.hpp"
#include "../standard/movieclip_control_input.hpp"
#include "../swf/button_constants.h"
#include <new>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const fvm_detail::string HoverKey("avm2_mouse_hover"); /* [GC:] Last attached target receiving mouseOver. */
const fvm_detail::string PressKey("avm2_mouse_press"); /* [GC:] Press origin until release or scene removal. */
const fvm_detail::string ButtonKey("avm2_button_down"); /* Physical button state, independent of the press origin. */
const fvm_detail::string StagePointerKey("avm2_stage_pointer_input"); /* Owner opt-in for this Stage. */
const fvm_detail::string TextPressKey("avm2_text_pointer_press"); /* Field whose caret was set by this press. */


/* EN: Snapshot pointer fields for a single host transition.
 * RU: Сохранить поля указателя для одного перехода хоста. */
struct Pointer
{
    double x;                /* Horizontal stage pixels. */
    double y;                /* Vertical stage pixels. */
    double delta;            /* Raw signed wheel delta in lines. */
    bool down;               /* Primary button state at delivery. */
    FVM_KeyboardState keys;  /* Host-supplied modifier snapshot. */
};


/* [GC:] EN: Deliver a MouseEvent to a rooted target using its retained ancestor suffix.
 * Coordinates are absolute on the stage and relative to the original target.
 * RU: Доставить MouseEvent удерживаемой цели по сохранённой части пути предков.
 * Координаты абсолютны на сцене и относительны к исходной цели. */
FVM_Result deliver_mouse_path(FVM_Object &target, LoaderEvent id, FVM_Object *related, const Pointer &pointer,
                              const fvm_detail::vector<FVM_Value> &path, size_t first_parent,
                              FVM_ExecutionWorkScope &work)
{
    if (target.resource_kind != FVM_RESOURCE_AVM2_STAGE && !attached_to_stage(&target))
    {
        return FVM_OK;
    }
    FVM_Value name;
    fvm_value_string(&name, loader_event_name(id));
    if (!event_path_listens(target, name, path, first_parent))
    {
        return FVM_OK;
    }
    const unsigned int flags = id == MouseRollOut || id == MouseRollOver ? 0 : FVM_AVM2_EVENT_BUBBLES;
    FVM_Object *event = 0;
    FVM_Result result = new_event(target.owner, name, id, flags, event);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(target.owner, event);
    double x = pointer.x, y = pointer.y;
    result = target_local(target, x, y);
    FVM_Value delta = number(id == MouseWheel ? pointer.delta : 0);
    if (result == FVM_OK)
    {
        result = coerce(target.owner, delta, IntType);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    event->indexed[EventClass] = number(NativeMouseEvent);
    event->indexed[InputStageX] = number(pointer.x);
    event->indexed[InputStageY] = number(pointer.y);
    event->indexed[InputLocalX] = number(x);
    event->indexed[InputLocalY] = number(y);
    event->indexed[InputRelated] = object(related);
    event->indexed[InputDelta] = delta;
    fvm_value_boolean(&event->indexed[InputButton], pointer.down);
    input_event_modifiers(*event, pointer.keys);
    return deliver_event_path(target, *event, path, work, 0, 0, first_parent);
}


/* [GC:] EN: Capture the current path for an ordinary mouse event and deliver it.
 * RU: Сохранить текущий путь для обычного события мыши и доставить событие. */
FVM_Result deliver_mouse(FVM_Object &target, LoaderEvent id, const Pointer &pointer, FVM_ExecutionWorkScope &work)
{
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope roots(target.owner, path);
    const FVM_Result result = capture_event_path(target, path, work);
    return result == FVM_OK ? deliver_mouse_path(target, id, 0, pointer, path, 0, work) : result;
}


/* [GC:] EN: Freeze both display paths before dispatch and delimit their distinct branches.
 * Exit from leaf to ancestor and enter from ancestor to leaf. Stage is the common root.
 * RU: Сохранить оба пути до доставки и найти их отдельные ветви.
 * Выход идёт от листа к предкам, вход от предков к листу. Stage служит общим корнем. */
FVM_Result hover_transition(FVM_Object &stage, FVM_Object *old, FVM_Object &target, const Pointer &pointer,
                            FVM_ExecutionWorkScope &work)
{
    fvm_detail::vector<FVM_Value> from, to;
    FVM_ValueVectorRootScope old_path(stage.owner, from), new_path(stage.owner, to);
    FVM_Result result = FVM_OK;
    if (old)
    {
        from.push_back(object(old));
        result = capture_event_path(*old, from, work);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    to.push_back(object(&target));
    result = capture_event_path(target, to, work);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t leaving = from.size();
    size_t entering = to.size();
    if (leaving && from[leaving - 1].object == &stage)
    {
        --leaving;
    }
    if (entering && to[entering - 1].object == &stage)
    {
        --entering;
    }
    while (leaving && entering && from[leaving - 1].object == to[entering - 1].object)
    {
        --leaving;
        --entering;
    }
    if (old)
    {
        result = deliver_mouse_path(*old, MouseOut, &target, pointer, from, 1, work);
    }
    for (size_t i = 0; result == FVM_OK && i < leaving; ++i)
    {
        result = deliver_mouse_path(*from[i].object, MouseRollOut, &target, pointer, from, i + 1, work);
    }
    for (size_t i = entering; result == FVM_OK && i; --i)
    {
        result = deliver_mouse_path(*to[i - 1].object, MouseRollOver, old, pointer, to, i, work);
    }
    return result == FVM_OK ? deliver_mouse_path(target, MouseOver, old, pointer, to, 1, work) : result;
}


/* EN: Prefer a released non-modifier from the old host snapshot.
 * RU: Выбирать отпущенную обычную клавишу из предыдущего снимка хоста прежде модификатора. */
unsigned int released_key(const FVM_KeyboardState &previous, const FVM_KeyboardState &current)
{
    unsigned int modifier = 0;
    for (unsigned int code = FVM_KEYBOARD_FIRST_CODE; code < FVM_KEYBOARD_CODE_COUNT; ++code)
    {
        if (previous.down[code] && !current.down[code])
        {
            if (code != FVM_KEY_SHIFT && code != FVM_KEY_CONTROL && code != FVM_KEY_ALT)
            {
                return code;
            }
            modifier = code;
        }
    }
    return modifier;
}


/* [GC:] EN: Deliver focus id to an attached target within the given work and frame budget.
 * The event retains related. Return any failure from the listeners.
 * RU: Доставить событие id прикреплённой цели в пределах бюджета работы и кадра.
 * Событие удерживает related. Вернуть ошибку обработчиков при её возникновении. */
FVM_Result deliver_focus(FVM_Object *target, FVM_Object *related, LoaderEvent id,
                         FVM_ExecutionWorkScope &work, size_t available, unsigned int depth, bool *allowed = 0)
{
    if (!target || (target->resource_kind != FVM_RESOURCE_AVM2_STAGE && !attached_to_stage(target)))
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope roots(target->owner, path);
    FVM_Object *event = 0;
    const unsigned int flags = allowed ? FVM_AVM2_EVENT_BUBBLES | FVM_AVM2_EVENT_CANCELABLE : FVM_AVM2_EVENT_BUBBLES;
    const FVM_Result result = prepare_input_event(*target, id, path, work, event, flags);
    if (result != FVM_OK || !event)
    {
        return result;
    }
    FVM_ObjectRootScope retained(target->owner, event);
    event->indexed[EventClass] = number(NativeFocusEvent);
    event->indexed[InputRelated] = object(related);
    fvm_value_boolean(&event->indexed[InputShift], id != MouseFocusChange && target->owner->keyboard.down[FVM_KEY_SHIFT]);
    if (id == KeyFocusChange)
    {
        event->indexed[InputKey] = number(FVM_KEY_TAB);
    }
    const FVM_Result delivered = deliver_event_path(*target, *event, path, work, available, depth);
    if (allowed)
    {
        *allowed = !(event_flags(*event) & FVM_AVM2_EVENT_CANCELLED);
    }
    return delivered;
}


/* [GC:] EN: Select the nearest eligible recipient of a press, or clear focus on a miss.
 * RU: Найти ближайшего допустимого получателя фокуса при нажатии либо снять фокус при промахе. */
FVM_Result mouse_focus(FVM_Object &stage, FVM_Object *target, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = stage.owner;
    FVM_Object *before = 0;
    FVM_Result result = input_focus(stage, before);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope before_root(context, before);
    const unsigned long revision = context->keyboard_focus_revision;
    FVM_Object *next = 0;
    result = pointer_focus_target(stage, target, work, next);
    if (result != FVM_OK)
    {
        return result;
    }
    if (before == next || context->keyboard_focus_revision != revision || (next && !attached_to_stage(next)))
    {
        return FVM_OK;
    }
    FVM_ObjectRootScope next_root(context, next);
    bool allowed = true;
    result = deliver_focus(before ? before : &stage, next, MouseFocusChange, work, 0, 0, &allowed);
    if (result != FVM_OK || !allowed || context->keyboard_focus_revision != revision ||
        (next && !attached_to_stage(next)))
    {
        return result;
    }
    return fvm_selection_focus_clip(context, next);
}


/* [GC:] EN: Set or extend the caret using the delivered Stage target. Recheck
 * focus and geometry after the guest's mouse handler, which can move the field.
 * RU: Поставить или расширить выделение на цели Stage. После обработчика
 * мыши проверить фокус и геометрию: гостевой код мог переместить поле. */
FVM_Result stage_text_pointer(FVM_Object &stage, FVM_Object *target, double x, double y, bool down)
{
    if (down)
    {
        stage.properties.erase(TextPressKey);
    }
    else
    {
        const Properties::const_iterator press = stage.properties.find(TextPressKey);
        if (press == stage.properties.end() || press->second.object != target)
        {
            return FVM_OK;
        }
    }
    FVM_Context *context = stage.owner;
    FVM_Object *field = fvm_movieclip_text_field(target);
    if (!fvm_textfield_is_input(field) || !attached_to_stage(target))
    {
        return FVM_OK;
    }
    FVM_Object *focus = 0;
    FVM_Result result = fvm_input_get_keyboard_focus(context, &focus);
    if (result != FVM_OK || focus != target)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, field);
    long scalar = -1;
    result = fvm_movieclip_text_pointer_scalar(context, target, field, x, y, scalar);
    if (result == FVM_OK && scalar >= 0)
    {
        result = fvm_textfield_select_scalar(context, field, static_cast<size_t>(scalar),
            !down || context->keyboard.down[FVM_KEY_SHIFT]);
        if (result == FVM_OK && down && attached_to_stage(target))
        {
            stage.properties[TextPressKey] = object(target);
        }
    }
    return result;
}
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result secondary_stage_click(FVM_Context *context, double x, double y, FVM_ExecutionWorkScope &work)
{
    FVM_Object *stage = 0;
    FVM_Result result = find_input_stage(context, stage);
    if (result != FVM_OK || !stage)
    {
        return result;
    }
    FVM_ObjectRootScope retained_stage(context, stage);
    FVM_Object *target = 0;
    result = pointer_target(*stage, x, y, work, target);
    if (result != FVM_OK || !target)
    {
        return result;
    }
    FVM_ObjectRootScope retained_target(context, target);
    FVM_StageUpdateEventScope redraw(context, true);
    const Pointer pointer = {x, y, 0, false, context->keyboard};
    return deliver_mouse(*target, MouseRightClick, pointer, work);
}


/* [GC:] EN/RU: Independent middle button / Отдельная средняя кнопка. */
FVM_Result middle_stage_pointer(FVM_Context *context, bool down, double x, double y, FVM_ExecutionWorkScope &work)
{
    FVM_Object *stage = 0;
    FVM_Result result = find_input_stage(context, stage);
    if (result != FVM_OK || !stage)
    {
        return result;
    }
    FVM_ObjectRootScope retained_stage(context, stage);
    FVM_Object *target = 0;
    result = pointer_target(*stage, x, y, work, target);
    if (result != FVM_OK || !target)
    {
        return result;
    }
    FVM_ObjectRootScope retained_target(context, target);
    FVM_StageUpdateEventScope redraw(context, true);
    const Pointer pointer = {x, y, 0, false, context->keyboard};
    return deliver_mouse(*target, down ? MouseMiddleDown : MouseMiddleUp, pointer, work);
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result mouse_stage_event(FVM_Context *context, FVM_MouseEventType type, double x, double y, bool wheel, double delta,
                             FVM_ExecutionWorkScope &work)
{
    FVM_Object *stage = 0;
    FVM_Result result = find_input_stage(context, stage);
    if (result != FVM_OK || !stage)
    {
        return result;
    }
    FVM_ObjectRootScope stage_root(context, stage);
    FullscreenGesture gesture(*stage, !wheel && (type == FVM_MOUSE_EVENT_DOWN || type == FVM_MOUSE_EVENT_UP));
    Player9InputScope clipboard(*context, !wheel && (type == FVM_MOUSE_EVENT_DOWN || type == FVM_MOUSE_EVENT_UP));
    FVM_Object *old = 0;
    FVM_Object *press = 0;
    private_object(stage, HoverKey.c_str(), old);
    private_object(stage, PressKey.c_str(), press);
    FVM_ObjectRootScope old_root(context, old), press_root(context, press);
    FVM_Object *target = 0;
    result = pointer_target(*stage, x, y, work, target);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope target_root(context, target);
    const bool down = !wheel && type == FVM_MOUSE_EVENT_DOWN;
    const bool up = !wheel && type == FVM_MOUSE_EVENT_UP;
    const Properties::const_iterator held = stage->properties.find(ButtonKey);
    const bool was_down = held != stage->properties.end() && held->second.boolean;
    const bool moving_press = !wheel && !down && was_down && press != target;
    const bool menu_out = moving_press && tracks_menu(press);
    const bool menu_in = moving_press && (menu_out || !press || press == stage) && tracks_menu(target);
    FVM_Object *original_press = press;
    if (menu_out || menu_in)
    {
        press = menu_in ? target : 0;
        if (!up)
        {
            stage->properties[PressKey] = object(press);
        }
    }
    const bool click = up && press == target;
    double released_at = -1;
    if (click)
    {
        fvm_timer_read(&released_at);
    }
    if (old != target)
    {
        stage->properties[HoverKey] = object(target);
    }
    if (down || up)
    {
        stage->properties[PressKey] = object(down ? target : 0);
        fvm_value_boolean(&stage->properties[ButtonKey], down);
    }
    const Pointer pointer = {x, y, delta, down || (!up && was_down), context->keyboard};
    FVM_StageUpdateEventScope redraw(context, true);
    if (old != target && fvm_movieclip_is_as3_button(old) && attached_to_stage(old))
    {
        result = fvm_movieclip_button_frame(context, old, FVM_BUTTON_UP_FRAME,
            original_press == old ? (menu_out ? FVM_SWF_BUTTON_MENU_OUT : 0) : FVM_SWF_BUTTON_OVER_IDLE);
    }
    if (result == FVM_OK && (old != target || down || up || menu_in) && fvm_movieclip_is_as3_button(target))
    {
        const unsigned int frame = !pointer.down ? FVM_BUTTON_OVER_FRAME :
            (down || press == target) ? FVM_BUTTON_DOWN_FRAME : FVM_BUTTON_UP_FRAME;
        const unsigned int sound = down ? FVM_SWF_BUTTON_PRESS : click ? FVM_SWF_BUTTON_RELEASE :
            menu_in ? FVM_SWF_BUTTON_MENU_IN : pointer.down ? 0 : FVM_SWF_BUTTON_IDLE_OVER;
        result = fvm_movieclip_button_frame(context, target, frame, sound);
    }
    if (result == FVM_OK && old != target)
    {
        result = hover_transition(*stage, old, *target, pointer, work);
    }
    const LoaderEvent id = wheel ? MouseWheel : down ? MouseDown : up ? MouseUp : MouseMove;
    if (result == FVM_OK && down && (target == stage || attached_to_stage(target)))
    {
        result = mouse_focus(*stage, target, work);
    }
    if (result == FVM_OK)
    {
        result = deliver_mouse(*target, id, pointer, work);
    }
    if (result == FVM_OK && wheel && attached_to_stage(target))
    {
        result = scroll_text_wheel(*target, delta);
    }
    if (result == FVM_OK && !wheel && stage->properties.find(StagePointerKey) != stage->properties.end())
    {
        if (up)
        {
            stage->properties.erase(TextPressKey);
        }
        else if (down || was_down)
        {
            result = stage_text_pointer(*stage, target, x, y, down);
        }
    }
    if (up)
    {
        if (result == FVM_OK && click && (target == stage || attached_to_stage(target)))
        {
            return deliver_mouse(*target, next_pointer_click(*stage, *target, released_at), pointer, work);
        }
        discard_pointer_click(*stage, false);
    }
    return result;
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result keyboard_stage_event(FVM_Context *context, const FVM_KeyboardState &previous, bool pressed,
                                 FVM_ExecutionWorkScope &work)
{
    FVM_Object *stage = 0;
    FVM_Result result = find_input_stage(context, stage);
    if (result != FVM_OK || !stage)
    {
        return result;
    }
    FVM_ObjectRootScope stage_root(context, stage);
    FullscreenGesture gesture(*stage, pressed);
    Player9InputScope clipboard(*context, pressed);
    FVM_Object *focus = 0;
    result = input_focus(*stage, focus);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object &target = focus ? *focus : *stage;
    FVM_ObjectRootScope target_root(context, &target);
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope roots(context, path);
    FVM_Object *event = 0;
    result = prepare_input_event(target, pressed ? KeyDown : KeyUp, path, work, event);
    if (result != FVM_OK || !event)
    {
        return result;
    }
    FVM_ObjectRootScope event_root(context, event);
    const FVM_KeyboardState &keys = context->keyboard;
    const unsigned int code = pressed ? keys.last_code : released_key(previous, keys);
    const unsigned int ascii = keys.last_ascii;
    event->indexed[EventClass] = number(NativeKeyboardEvent);
    event->indexed[InputChar] = number(ascii);
    event->indexed[InputKey] = number(code);
    input_event_modifiers(*event, keys);
    FVM_StageUpdateEventScope redraw(context, true);
    return deliver_event_path(target, *event, path, work);
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result focus_stage_event(FVM_Context *context, FVM_Object *previous, FVM_Object *next,
                              FVM_ExecutionWorkScope &work, size_t available, unsigned int depth)
{
    if (previous == next || !context->avm2_domains)
    {
        return FVM_OK;
    }
    const unsigned long revision = context->keyboard_focus_revision;
    const FVM_Result result = deliver_focus(previous, next, FocusOut, work, available, depth);
    return result == FVM_OK && revision == context->keyboard_focus_revision ?
        deliver_focus(next, previous, FocusIn, work, available, depth) : result;
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result allow_tab_focus(FVM_Context *context, FVM_Object *previous, FVM_Object *next,
                           FVM_ExecutionWorkScope &work, bool &allowed)
{
    allowed = true;
    FVM_Object *stage = 0;
    const FVM_Result status = find_input_stage(context, stage);
    if (status != FVM_OK || !stage)
    {
        return status;
    }
    FVM_ObjectRootScope retained(context, stage), next_root(context, next);
    FVM_Object *target = attached_to_stage(previous) ? previous : stage;
    FVM_ObjectRootScope target_root(context, target);
    const unsigned long revision = context->keyboard_focus_revision;
    const FVM_Result result = deliver_focus(target, next, KeyFocusChange, work, 0, 0, &allowed);
    allowed = allowed && revision == context->keyboard_focus_revision && attached_to_stage(next);
    return result;
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
void discard_detached_pointer(FVM_Context *context)
{
    FVM_Object *stage = 0;
    if (main_stage(context, false, stage) != FVM_OK || !stage)
    {
        return;
    }
    const fvm_detail::string *const keys[] = {&HoverKey, &PressKey, &TextPressKey};
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        const Properties::const_iterator stored = stage->properties.find(*keys[i]);
        if (stored != stage->properties.end() && stored->second.type == FVM_VALUE_OBJECT &&
            stored->second.object != stage && !attached_to_stage(stored->second.object))
        {
            stage->properties.erase(*keys[i]);
        }
    }
    discard_pointer_click(*stage, true);
}

#include "input_cancel.inc"
}


/* [GC:] EN/RU: See stage_pointer_input.h. / См. stage_pointer_input.h. */
extern "C" FVM_Result fvm_enable_stage_pointer_input(FVM_Context *context)
try
{
    if (!context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *stage = 0;
    const FVM_Result result = fvm_avm2::find_input_stage(context, stage);
    if (result != FVM_OK || !stage)
    {
        return result == FVM_OK ? FVM_NOT_FOUND : result;
    }
    fvm_value_boolean(&stage->properties[fvm_avm2::StagePointerKey], true);
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}


/* EN/RU: See stage_pointer_input.h. / См. stage_pointer_input.h. */
extern "C" int fvm_stage_pointer_input_enabled(FVM_Context *context, FVM_Object *root)
{
    if (!context || !root)
    {
        return 0;
    }
    FVM_Object *stage = fvm_avm2::presented_scene(context, root);
    return stage && stage->resource_kind == FVM_RESOURCE_AVM2_STAGE &&
        stage->properties.find(fvm_avm2::StagePointerKey) != stage->properties.end();
}
