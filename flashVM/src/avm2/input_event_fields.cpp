/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct, read and write typed pointer, focus and keyboard events.
 * RU: Создавать, читать и менять поля событий указателя, фокуса и клавиатуры.
 */
#include "input_events.hpp"
#include "input_event_fields.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "stage.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_state.hpp"
#include <limits>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Describe a positional constructor field and its matching public property.
 * RU: Описать позиционное поле конструктора и соответствующее публичное свойство. */
struct Member
{
    const char *name; /* Exact property spelling. */
    InputSlot slot;  /* Managed storage position. */
    Type type;       /* AS3 conversion and default value selector. */
};

const Member Mouse[] = {
    {"localX", InputLocalX, NumberType}, {"localY", InputLocalY, NumberType},
    {"relatedObject", InputRelated, InteractiveObjectType}, {"ctrlKey", InputCtrl, BooleanType},
    {"altKey", InputAlt, BooleanType}, {"shiftKey", InputShift, BooleanType}, {"buttonDown", InputButton, BooleanType},
    {"delta", InputDelta, IntType}
}; /* MouseEvent arguments following type, bubbles and cancelable. */

const Member Keyboard[] = {
    {"charCode", InputChar, UIntType}, {"keyCode", InputKey, UIntType}, {"keyLocation", InputLocation, UIntType},
    {"ctrlKey", InputCtrl, BooleanType}, {"altKey", InputAlt, BooleanType}, {"shiftKey", InputShift, BooleanType}
}; /* KeyboardEvent arguments following type, bubbles and cancelable. */

/* EN: FP10.1 positional fields followed by the extra non-constructor flag.
 * RU: Позиционные поля FP10.1 и дополнительный признак вне конструктора. */
const Member Touch[] = {
    {"touchPointID", InputTouchId, IntType}, {"isPrimaryTouchPoint", InputPrimary, BooleanType},
    {"localX", InputLocalX, NumberType}, {"localY", InputLocalY, NumberType},
    {"sizeX", InputSizeX, NumberType}, {"sizeY", InputSizeY, NumberType},
    {"pressure", InputPressure, NumberType}, {"relatedObject", InputRelated, InteractiveObjectType},
    {"ctrlKey", InputCtrl, BooleanType}, {"altKey", InputAlt, BooleanType}, {"shiftKey", InputShift, BooleanType},
    {"commandKey", InputCommand, BooleanType}, {"controlKey", InputControl, BooleanType},
    {"isRelatedObjectInaccessible", InputRelatedInaccessible, BooleanType}
};

/* EN: Constructor order differs for each concrete gesture event class.
 * RU: Порядок параметров конструктора различается у конкретных классов жестов. */
const Member Gesture[] = {
    {"phase", InputGesturePhase, StringType}, {"localX", InputLocalX, NumberType},
    {"localY", InputLocalY, NumberType}, {"ctrlKey", InputCtrl, BooleanType},
    {"altKey", InputAlt, BooleanType}, {"shiftKey", InputShift, BooleanType},
    {"commandKey", InputCommand, BooleanType}, {"controlKey", InputControl, BooleanType}
};
const Member TransformGesture[] = {
    {"phase", InputGesturePhase, StringType}, {"localX", InputLocalX, NumberType},
    {"localY", InputLocalY, NumberType}, {"scaleX", InputScaleX, NumberType},
    {"scaleY", InputScaleY, NumberType}, {"rotation", InputRotation, NumberType},
    {"offsetX", InputOffsetX, NumberType}, {"offsetY", InputOffsetY, NumberType},
    {"ctrlKey", InputCtrl, BooleanType}, {"altKey", InputAlt, BooleanType},
    {"shiftKey", InputShift, BooleanType}, {"commandKey", InputCommand, BooleanType},
    {"controlKey", InputControl, BooleanType}
};
const Member PressAndTap[] = {
    {"phase", InputGesturePhase, StringType}, {"localX", InputLocalX, NumberType},
    {"localY", InputLocalY, NumberType}, {"tapLocalX", InputTapLocalX, NumberType},
    {"tapLocalY", InputTapLocalY, NumberType}, {"ctrlKey", InputCtrl, BooleanType},
    {"altKey", InputAlt, BooleanType}, {"shiftKey", InputShift, BooleanType},
    {"commandKey", InputCommand, BooleanType}, {"controlKey", InputControl, BooleanType}
};

const Member Focus[] = {
    {"relatedObject", InputRelated, InteractiveObjectType},
    {"shiftKey", InputShift, BooleanType}, {"keyCode", InputKey, UIntType}
}; /* FocusEvent arguments following type, bubbles and cancelable. */


/* EN: Return the ordered table and its length for an input event id.
 * RU: Вернуть упорядоченную таблицу и её длину для класса события ввода. */
const Member *members(GlobalNative id, size_t &count)
{
    if (id == NativeMouseEvent)
    {
        count = sizeof(Mouse) / sizeof(*Mouse);
        return Mouse;
    }
    if (id == NativeTouchEvent)
    {
        count = sizeof(Touch) / sizeof(*Touch);
        return Touch;
    }
    if (id == NativeGestureEvent)
    {
        count = sizeof(Gesture) / sizeof(*Gesture);
        return Gesture;
    }
    if (id == NativeTransformGestureEvent)
    {
        count = sizeof(TransformGesture) / sizeof(*TransformGesture);
        return TransformGesture;
    }
    if (id == NativePressAndTapGestureEvent)
    {
        count = sizeof(PressAndTap) / sizeof(*PressAndTap);
        return PressAndTap;
    }
    if (id == NativeKeyboardEvent)
    {
        count = sizeof(Keyboard) / sizeof(*Keyboard);
        return Keyboard;
    }
    if (id == NativeFocusEvent)
    {
        count = sizeof(Focus) / sizeof(*Focus);
        return Focus;
    }
    count = 0;
    return 0;
}


/* EN: Return the typed event class, or NoNative for a base or loader event.
 * RU: Вернуть класс типизированного события либо NoNative для Event или события загрузки. */
GlobalNative event_type(const FVM_Object &event)
{
    const FVM_Value id = load_slot(&event, EventClass);
    return id.type == FVM_VALUE_NUMBER ? static_cast<GlobalNative>(id.number) : NoNative;
}


/* EN: Read the stored field or its constructor default when missing.
 * RU: Прочитать сохранённое поле либо значение конструктора по умолчанию. */
FVM_Value value_of(const FVM_Object &event, const Member &field)
{
    const Slots::const_iterator value = event.indexed.find(field.slot);
    if (value != event.indexed.end())
    {
        return value->second;
    }
    FVM_Value out;
    if (gesture_event_class(event_type(event)) && field.type == NumberType)
    {
        fvm_value_number(&out, field.slot == InputScaleX || field.slot == InputScaleY ? 1 : 0);
    }
    else
    {
        default_value(field.type, out);
    }
    return out;
}


/* [GC:] EN: Return a native coordinate snapshot or project script-local x and y to Stage.
 * RU: Вернуть снимок координаты либо спроецировать локальные x и y скрипта на Stage. */
FVM_Result stage_position(FVM_Object &event, bool horizontal, FVM_Value &out, bool tap = false)
{
    const InputSlot slot = tap ? (horizontal ? InputTapStageX : InputTapStageY) :
        (horizontal ? InputStageX : InputStageY);
    out = load_slot(&event, slot);
    if (out.type == FVM_VALUE_NUMBER)
    {
        return FVM_OK;
    }
    FVM_Object *target = load_object(&event, EventTarget);
    const double x = value_of(event, tap ? PressAndTap[3] : Mouse[0]).number;
    const double y = value_of(event, tap ? PressAndTap[4] : Mouse[1]).number;
    if (!target || is_stage(event.owner, object(target)) || target->resource_kind != FVM_RESOURCE_MOVIECLIP)
    {
        out = number(horizontal ? x : y);
        return FVM_OK;
    }
    FVM_NativeCallGuard guard(event.owner);
    FVM_Affine world;
    const FVM_Result result = fvm_movieclip_world_matrix(event.owner, target, world);
    if (result == FVM_OK)
    {
        out = number(horizontal ? world.xx * x + world.xy * y + world.x0 :
            world.yx * x + world.yy * y + world.y0);
    }
    return result;
}
}


/* EN/RU: See input_events.hpp. / См. input_events.hpp. */
size_t input_event_arity(GlobalNative id)
{
    size_t count = 0;
    members(id, count);
    return 3 + count - (id == NativeTouchEvent ? 1 : 0);
}


/* EN/RU: See input_events.hpp. / См. input_events.hpp. */
Type input_event_field_type(GlobalNative id, const FVM_Value &name, bool &writable)
{
    writable = false;
    if (((id == NativeMouseEvent || id == NativeTouchEvent || gesture_event_class(id)) &&
        (load_name(name, "stageX") || load_name(name, "stageY"))) ||
        (id == NativePressAndTapGestureEvent && (load_name(name, "tapStageX") || load_name(name, "tapStageY"))))
    {
        return NumberType;
    }
    size_t count = 0;
    const Member *fields = members(id, count);
    for (size_t i = 0; i < count; ++i)
    {
        if (load_name(name, fields[i].name))
        {
            writable = true;
            return fields[i].type;
        }
    }
    return AnyType;
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result init_input_event(FVM_Object &event, GlobalNative id, size_t count, const FVM_Value *args)
{
    size_t length = 0;
    const Member *fields = members(id, length);
    if (!fields)
    {
        return FVM_OK;
    }
    event.indexed[EventClass] = number(id);
    for (size_t i = 0; i < length && i + 3 < count; ++i)
    {
        FVM_Value value = args[i + 3];
        const FVM_Result result = coerce(event.owner, value, fields[i].type);
        if (result != FVM_OK)
        {
            return result;
        }
        event.indexed[fields[i].slot] = value;
    }
    return FVM_OK;
}


/* EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result read_input_event(FVM_Object &event, const FVM_Value &name, FVM_Value &out)
{
    const GlobalNative type = event_type(event);
    if (type == NativePressAndTapGestureEvent && (load_name(name, "tapStageX") || load_name(name, "tapStageY")))
    {
        return stage_position(event, load_name(name, "tapStageX"), out, true);
    }
    if ((type == NativeMouseEvent || type == NativeTouchEvent || gesture_event_class(type)) &&
        (load_name(name, "stageX") || load_name(name, "stageY")))
    {
        return stage_position(event, load_name(name, "stageX"), out);
    }
    size_t count = 0;
    const Member *fields = members(type, count);
    for (size_t i = 0; i < count; ++i)
    {
        if (load_name(name, fields[i].name))
        {
            out = value_of(event, fields[i]);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result write_input_event(FVM_Object &event, const FVM_Value &name, const FVM_Value &value)
{
    size_t count = 0;
    const Member *fields = members(event_type(event), count);
    for (size_t i = 0; i < count; ++i)
    {
        const Member &field = fields[i];
        if (load_name(name, field.name))
        {
            FVM_Value converted = value;
            const FVM_Result result = coerce(event.owner, converted, field.type);
            if (result == FVM_OK)
            {
                event.indexed[field.slot] = converted;
                if (field.slot == InputLocalX || field.slot == InputLocalY)
                {
                    event.indexed.erase(InputStageX);
                    event.indexed.erase(InputStageY);
                }
                else if (field.slot == InputTapLocalX || field.slot == InputTapLocalY)
                {
                    event.indexed.erase(InputTapStageX);
                    event.indexed.erase(InputTapStageY);
                }
            }
            return result;
        }
    }
    return FVM_NOT_FOUND;
}
}
