/* Copyright (c) 2026 bhgv
 * EN: Maintain hover and press tracking for authored buttons across input events.
 * RU: Поддержание наведения и захвата авторских кнопок между событиями указателя.
 */
#include "movieclip_control_input.hpp"
#include "movieclip_mask.hpp"
#include "movieclip_button.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_state.hpp"
#include "movieclip_storage.hpp"
#include "movieclip_viewport.hpp"
#include "text_edit.hpp"
#include "text_display.hpp"
#include "flashvm/keyboard.h"
#include "../swf/button_constants.h"
#include "flashvm/clip_actions.h"
#include "flashvm/input.h"
#include "../avm2/domain_resource.hpp"

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Read a dynamic Boolean control property once using normal AVM1 coercion.
 * RU: Прочитать динамическое логическое свойство с обычным преобразованием AVM1. */
FVM_Result flag(FVM_Context *context, FVM_Object *clip, const char *name, bool &enabled)
{
    FVM_Value value, converted;
    FVM_Result result = fvm_object_get(context, clip, name, &value);
    if (result == FVM_OK)
    {
        result = fvm_exec_to_boolean(context, &value, &converted);
    }
    if (result == FVM_OK)
    {
        enabled = converted.boolean != 0;
    }
    return result;
}


/* [GC:] EN: Resolve one retained input target and discard a stale detached edge.
 * RU: Получить сохранённую цель ввода и убрать отсоединённую ссылку. */
FVM_Result retained(FVM_Context *context, FVM_Object *data, const char *key, FVM_Object *&clip)
{
    clip = 0;
    if (private_object(data, key, clip) != FVM_OK || !clip)
    {
        return FVM_OK;
    }
    bool removed = false;
    const FVM_Result result = fvm_movieclip_scene_removed(context, clip, &removed);
    if (result == FVM_OK && removed)
    {
        data->properties.erase(key);
        clip = 0;
    }
    return result;
}


/* [GC:] EN: Read the field-local insertion point through its native display matrix.
 * RU: Получить локальную позицию вставки через нативную матрицу поля. */
FVM_Result field_point(FVM_Context *context, FVM_Object *clip, FVM_Object *field, double x, double y, long &scalar)
{
    scalar = -1;
    FVM_Affine matrix;
    FVM_Result result = fvm_movieclip_world_matrix(context, clip, matrix);
    if (result != FVM_OK)
    {
        return result;
    }
    const double determinant = matrix.xx * matrix.yy - matrix.xy * matrix.yx;
    if (!determinant)
    {
        return FVM_OK;
    }
    FVM_Value left, top;
    result = fvm_object_get(context, field, "_x", &left);
    if (result == FVM_OK)
    {
        result = fvm_object_get(context, field, "_y", &top);
    }
    if (result != FVM_OK || left.type != FVM_VALUE_NUMBER || top.type != FVM_VALUE_NUMBER)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    x -= matrix.x0;
    y -= matrix.y0;
    const double local_x = (matrix.yy * x - matrix.xy * y) / determinant - left.number;
    const double local_y = (-matrix.yx * x + matrix.xx * y) / determinant - top.number;
    return fvm_textfield_scalar_at(context, field, local_x, local_y, scalar);
}


/* [GC:] EN: Test the field at coordinates already admitted by its clip.
 * RU: Проверить поле в координатах, уже допущенных его клипом. */
FVM_Result selectable_scalar(FVM_Context *context, FVM_Object *clip, FVM_Object *field,
    double x, double y, long &scalar)
{
    bool hit = false;
    scalar = -1;
    FVM_Result result = flag(context, field, "selectable", hit);
    if (result == FVM_OK && hit)
    {
        result = flag(context, field, "_visible", hit);
    }
    return result == FVM_OK && hit ? field_point(context, clip, field, x, y, scalar) : result;
}


/* [GC:] EN: Scan the captured painter order backwards, ignoring disabled buttons.
 * RU: Обойти снимок от передних элементов, пропуская отключённые кнопки. */
FVM_Result pick(FVM_Context *context, const fvm_detail::vector<FVM_Object *> &controls, double x, double y,
    FVM_ExecutionWorkScope &work, FVM_Object *&target, long &scalar)
{
    target = 0;
    for (size_t i = controls.size(); i; --i)
    {
        FVM_Object *clip = controls[i - 1];
        double candidate_x = x;
        double candidate_y = y;
        FVM_Result result = work.step();
        bool hit = false;
        if (result == FVM_OK)
        {
            result = fvm_movieclip_pointer_visible(context, clip, candidate_x, candidate_y, hit);
        }
        FVM_Object *field = fvm_movieclip_text_field(clip);
        if (result == FVM_OK && hit && field)
        {
            result = selectable_scalar(context, clip, field, candidate_x, candidate_y, scalar);
            hit = scalar >= 0;
        }
        else if (result == FVM_OK && hit)
        {
            result = flag(context, clip, "enabled", hit);
            if (result == FVM_OK && hit)
            {
                result = fvm_movieclip_button_hit(context, clip, candidate_x, candidate_y, hit);
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (hit)
        {
            target = clip;
            break;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Move hover between two attached targets and deliver leave before enter.
 * RU: Перенести наведение между элементами, доставив выход перед входом. */
FVM_Result hover(FVM_Context *context, FVM_Object *data, FVM_Object *old, FVM_Object *target,
    FVM_ExecutionWorkScope &work)
{
    if (old == target)
    {
        return FVM_OK;
    }
    data->properties.erase("button_hover");
    FVM_Result result = old ? fvm_movieclip_button_transition(context, old, FVM_SWF_BUTTON_OVER_IDLE,
        FVM_BUTTON_UP_FRAME, "onRollOut", work) : FVM_OK;
    if (result != FVM_OK || !target)
    {
        return result;
    }
    bool removed = false;
    result = fvm_movieclip_scene_removed(context, target, &removed);
    if (result == FVM_OK && !removed)
    {
        data->properties.set("button_hover", object(target));
        result = fvm_movieclip_button_transition(context, target, FVM_SWF_BUTTON_IDLE_OVER,
            FVM_BUTTON_OVER_FRAME, "onRollOver", work);
    }
    return result;
}


/* [GC:] EN: Update a held button's inside/outside state using the prepared point.
 * RU: Обновить фазу захваченной кнопки по подготовленной точке. */
FVM_Result drag(FVM_Context *context, FVM_Object *data, FVM_Object *pressed, bool inside,
    FVM_ExecutionWorkScope &work)
{
    const bool was_inside = data->properties.find("button_outside") == data->properties.end();
    if (was_inside == inside)
    {
        return FVM_OK;
    }
    if (inside)
    {
        data->properties.erase("button_outside");
    }
    else
    {
        data->properties.set("button_outside", number(1));
    }
    return fvm_movieclip_button_transition(context, pressed,
        inside ? FVM_SWF_BUTTON_DRAG_IN : FVM_SWF_BUTTON_DRAG_OUT, inside ? FVM_BUTTON_DOWN_FRAME : FVM_BUTTON_UP_FRAME,
        inside ? "onDragOver" : "onDragOut", work);
}


/* [GC:] EN: Transfer a held pointer across two TrackAsMenu targets.
 * RU: Передать захват между кнопками с TrackAsMenu. */
FVM_Result menu_move(FVM_Context *context, FVM_Object *data, FVM_Object *pressed, FVM_Object *target,
    FVM_ExecutionWorkScope &work)
{
    FVM_Result result = FVM_OK;
    if (pressed)
    {
        data->properties.erase("button_press");
        data->properties.erase("button_hover");
        result = fvm_movieclip_button_transition(context, pressed, FVM_SWF_BUTTON_MENU_OUT,
            FVM_BUTTON_UP_FRAME, "onDragOut", work);
    }
    if (result != FVM_OK || !target)
    {
        return result;
    }
    bool menu = false;
    result = flag(context, target, "trackAsMenu", menu);
    if (result == FVM_OK && menu)
    {
        bool removed = false;
        result = fvm_movieclip_scene_removed(context, target, &removed);
        if (result == FVM_OK && !removed)
        {
            data->properties.set("button_press", object(target));
            data->properties.set("button_hover", object(target));
            result = fvm_movieclip_button_transition(context, target, FVM_SWF_BUTTON_MENU_IN,
                FVM_BUTTON_DOWN_FRAME, "onDragOver", work);
        }
    }
    return result;
}
}


#include "movieclip_control_hit.inc"

/* [GC:] EN/RU: See movieclip_control_input.hpp. / См. movieclip_control_input.hpp. */
FVM_Result fvm_movieclip_text_pointer_scalar(FVM_Context *context, FVM_Object *clip, FVM_Object *field,
    double x, double y, long &scalar)
{
    bool visible = false;
    scalar = -1;
    const FVM_Result result = fvm_movieclip_pointer_visible(context, clip, x, y, visible);
    return result == FVM_OK && visible ? selectable_scalar(context, clip, field, x, y, scalar) : result;
}

/* [GC:] EN/RU: See movieclip_control_input.hpp. / См. movieclip_control_input.hpp. */
FVM_Result fvm_movieclip_pointer(FVM_Context *context, FVM_Object *root, unsigned long event,
    const fvm_detail::vector<FVM_Object *> &controls, FVM_ExecutionWorkScope &work)
{
    if (event != FVM_CLIP_EVENT_MOUSE_MOVE && event != FVM_CLIP_EVENT_MOUSE_DOWN && event != FVM_CLIP_EVENT_MOUSE_UP)
    {
        return FVM_OK;
    }
    FVM_Object *data = 0;
    FVM_Result result = state(root, data);
    if (result != FVM_OK ||
        (controls.empty() && data->properties.find("button_hover") == data->properties.end() &&
         data->properties.find("button_press") == data->properties.end() &&
         data->properties.find("button_held") == data->properties.end()))
    {
        return result;
    }
    FVM_Object *old = 0;
    FVM_Object *pressed = 0;
    FVM_Object *target = 0;
    result = retained(context, data, "button_hover", old);
    if (result == FVM_OK)
    {
        result = retained(context, data, "button_press", pressed);
    }
    double x = 0, y = 0;
    if (result == FVM_OK)
    {
        result = fvm_input_get_pointer(context, &x, &y);
    }
    long scalar = -1;
    if (result == FVM_OK)
    {
        result = pick(context, controls, x, y, work, target, scalar);
    }
    if (result != FVM_OK)
    {
        return result;
    }

    FVM_Object *text = fvm_movieclip_text_field(target);
    if (event == FVM_CLIP_EVENT_MOUSE_DOWN)
    {
        const bool avm2 = fvm_avm2_bound_domain(data) != 0;
        FVM_Object *focus = 0;
        result = fvm_input_get_keyboard_focus(context, &focus);
        if (result == FVM_OK && !avm2 && (text || fvm_movieclip_text_field(focus)))
        {
            result = fvm_selection_focus_clip(context, text ? target : 0);
        }
        if (result == FVM_OK && text && (!avm2 || focus == target))
        {
            result = fvm_textfield_select_scalar(context, text, (size_t)scalar,
                focus == target && context->keyboard.down[FVM_KEY_SHIFT]);
            if (result == FVM_OK)
            {
                data->properties.set("text_drag", object(target));
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else if (event == FVM_CLIP_EVENT_MOUSE_UP)
    {
        data->properties.erase("text_drag");
    }
    else if (text)
    {
        FVM_Object *dragged = 0;
        if (private_object(data, "text_drag", dragged) == FVM_OK && dragged == target)
        {
            result = fvm_textfield_select_scalar(context, text, (size_t)scalar, true);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    if (text)
    {
        target = 0;
    }

    if (event == FVM_CLIP_EVENT_MOUSE_DOWN)
    {
        if (data->properties.find("button_held") != data->properties.end())
        {
            return FVM_OK;
        }
        result = hover(context, data, old, target, work);
        if (result == FVM_OK)
        {
            data->properties.set("button_held", number(1));
            result = retained(context, data, "button_hover", target);
        }
        if (result == FVM_OK && target)
        {
            data->properties.set("button_press", object(target));
            result = fvm_movieclip_button_transition(context, target, FVM_SWF_BUTTON_PRESS, FVM_BUTTON_DOWN_FRAME,
                "onPress", work);
        }
        return result;
    }
    if (event == FVM_CLIP_EVENT_MOUSE_UP)
    {
        data->properties.erase("button_held");
        data->properties.erase("button_press");
        if (!pressed)
        {
            return hover(context, data, old, target, work);
        }
        if (pressed == target)
        {
            data->properties.erase("button_outside");
            return fvm_movieclip_button_transition(context, pressed, FVM_SWF_BUTTON_RELEASE, FVM_BUTTON_OVER_FRAME,
                "onRelease", work);
        }
        result = drag(context, data, pressed, false, work);
        data->properties.erase("button_outside");
        data->properties.erase("button_hover");
        if (result == FVM_OK)
        {
            result = fvm_movieclip_button_transition(context, pressed, FVM_SWF_BUTTON_OUT_UP, FVM_BUTTON_UP_FRAME,
                "onReleaseOutside", work);
        }
        return result == FVM_OK ? hover(context, data, 0, target, work) : result;
    }
    if (data->properties.find("button_held") == data->properties.end())
    {
        return hover(context, data, old, target, work);
    }
    bool menu = !pressed;
    if (pressed)
    {
        result = flag(context, pressed, "trackAsMenu", menu);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (menu)
    {
        return pressed == target ? FVM_OK : menu_move(context, data, pressed, target, work);
    }
    return drag(context, data, pressed, pressed == target, work);
}
