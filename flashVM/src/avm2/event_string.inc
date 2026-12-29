/* Copyright (c) 2026 bhgv
 * EN: Format base, input and payload events in the order used by Player 9.
 * RU: Форматировать базовые события, события ввода и их данные в порядке Player 9.
 */
namespace
{


/* EN: Describe the fields following those common to all Event instances.
 * RU: Описать поля после общей части экземпляров Event. */
struct InputFormat
{
    GlobalNative id;       /* The native class selected by the event. */
    const char *name;      /* Exact string representation's class name. */
    const char *const *fields; /* Borrowed array of public properties. */
    size_t count;          /* Number of entries in fields. */
};

const char *const FocusFields[] = {"relatedObject", "shiftKey", "keyCode"}; /* Focus event-specific fields. */
const char *const KeyboardFields[] = {"charCode", "keyCode", "keyLocation", "ctrlKey", "altKey", "shiftKey"}; /* Keyboard properties. */
const char *const MouseFields[] = {"localX", "localY", "stageX", "stageY", "relatedObject", "ctrlKey", "altKey",
    "shiftKey", "buttonDown", "delta"}; /* Pointer properties including derived stage coordinates. */

/* EN: Explicit touch data, including derived stage coordinates.
 * RU: Явные данные касания, включая вычисленные координаты сцены. */
const char *const TouchFields[] = {"touchPointID", "isPrimaryTouchPoint", "localX", "localY",
    "stageX", "stageY", "sizeX", "sizeY", "pressure", "relatedObject", "ctrlKey", "altKey",
    "shiftKey", "commandKey", "controlKey", "isRelatedObjectInaccessible"};

/* EN: Gesture fields in the readable native format. Historical subclass
 * toString bugs are not emulated in this portable representation.
 * RU: Поля жеста для читаемого нативного формата. Исторические ошибки
 * toString подклассов в переносимом представлении не эмулируются. */
const char *const GestureFields[] = {"phase", "localX", "localY", "stageX", "stageY",
    "ctrlKey", "altKey", "shiftKey", "commandKey", "controlKey"};
const char *const TransformGestureFields[] = {"phase", "localX", "localY", "stageX", "stageY",
    "scaleX", "scaleY", "rotation", "offsetX", "offsetY", "ctrlKey", "altKey", "shiftKey", "commandKey", "controlKey"};
const char *const PressAndTapFields[] = {"phase", "localX", "localY", "stageX", "stageY",
    "tapLocalX", "tapLocalY", "tapStageX", "tapStageY", "ctrlKey", "altKey", "shiftKey", "commandKey", "controlKey"};

const InputFormat InputFormats[] = {
    {NativeEvent, "Event", NULL, 0},
    {NativeTimerEvent, "TimerEvent", NULL, 0},
    {NativeFocusEvent, "FocusEvent", FocusFields, sizeof(FocusFields) / sizeof(*FocusFields)},
    {NativeKeyboardEvent, "KeyboardEvent", KeyboardFields, sizeof(KeyboardFields) / sizeof(*KeyboardFields)},
    {NativeMouseEvent, "MouseEvent", MouseFields, sizeof(MouseFields) / sizeof(*MouseFields)},
    {NativeTouchEvent, "TouchEvent", TouchFields, sizeof(TouchFields) / sizeof(*TouchFields)},
    {NativeGestureEvent, "GestureEvent", GestureFields, sizeof(GestureFields) / sizeof(*GestureFields)},
    {NativeTransformGestureEvent, "TransformGestureEvent", TransformGestureFields, sizeof(TransformGestureFields) / sizeof(*TransformGestureFields)},
    {NativePressAndTapGestureEvent, "PressAndTapGestureEvent", PressAndTapFields, sizeof(PressAndTapFields) / sizeof(*PressAndTapFields)}
}; /* Display class and ordered properties of base and input events. */


/* EN: Find built-in input fields, using the base Event layout for inherited formatting.
 * RU: Найти поля встроенного события, используя формат Event для унаследованного метода. */
const InputFormat &input_format(const FVM_Object &event)
{
    const FVM_Value id = load_slot(&event, EventClass);
    if (id.type == FVM_VALUE_NUMBER)
    {
        for (size_t i = 1; i < sizeof(InputFormats) / sizeof(*InputFormats); ++i)
        {
            if (id.number == InputFormats[i].id)
            {
                return InputFormats[i];
            }
        }
    }
    return InputFormats[0];
}


}


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Result EventOperation::format(FVM_Object &event, FVM_Value &out)
{
    const GlobalNative id = payload_event_id(event);
    const PayloadClass *entry = id == NativePermissionEvent && !air_permissions_admitted(event.owner) ?
        0 : payload_class(id);
    const InputFormat &input = input_format(event);
    FVM_Context *context = event.owner;
    /* EN: NetFilterEvent used this historical display name in the original player.
     * RU: NetFilterEvent использует историческое имя при форматировании в плеере. */
    const char *local = !entry ? input.name : entry->id == NativeNetFilterEvent ?
        "NetTransformEvent" : std::strchr(entry->qualified, ':') + 2;
    const char *const common[] = {"type", "bubbles", "cancelable", "eventPhase"};
    const size_t count = sizeof(common) / sizeof(*common);
    const char *const extra[] = {entry ? entry->first->name : NULL,
        entry && entry->second ? entry->second->name : NULL,
        entry && entry->third ? entry->third->name : NULL};
    const char *const *fields = entry ? extra : input.fields;
    const size_t length = entry ? (entry->third ? 3 : entry->second ? 2 : 1) : input.count;
    fvm_detail::vector<char> buffer;
    append(buffer, "[", 1);
    append(buffer, local, std::strlen(local));
    const unsigned int flags = event_flags(event);
    fvm_detail::vector<FVM_Value> values(count + length);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = load_slot(&event, EventName);
    fvm_value_boolean(&values[1], flags & FVM_AVM2_EVENT_BUBBLES);
    fvm_value_boolean(&values[2], flags & FVM_AVM2_EVENT_CANCELABLE);
    values[3] = load_slot(&event, EventPhase);
    if (event.resource_result_valid)
    {
        for (size_t i = 0; i < values.size(); ++i)
        {
            FVM_Value name;
            fvm_value_string(&name, i < count ? common[i] : fields[i - count]);
            const FVM_Result read = frame_.access_late(object(&event), name, NULL, values[i]);
            if (read != FVM_OK)
            {
                return read;
            }
        }
    }
    else if (entry)
    {
        values[count] = field_value(event, *entry->first);
        if (entry->second)
        {
            values[count + 1] = field_value(event, *entry->second);
        }
        if (entry->third)
        {
            values[count + 2] = field_value(event, *entry->third);
        }
    }
    else
    {
        for (size_t i = 0; i < length; ++i)
        {
            FVM_Value name;
            fvm_value_string(&name, fields[i]);
            const FVM_Result read = read_input_event(event, name, values[count + i]);
            if (read != FVM_OK)
            {
                return read;
            }
        }
    }
    for (size_t i = 0; i < values.size(); ++i)
    {
        const bool quoted = values[i].type == FVM_VALUE_STRING;
        const FVM_Result converted = frame_.coerce_operand(values[i], StringType, FVM_AVM2_NO_CLASS, true);
        if (converted != FVM_OK)
        {
            return converted;
        }
        const char *name = i < count ? common[i] : fields[i - count];
        append_field(buffer, name, std::strlen(name), values[i], quoted);
    }
    append(buffer, "]", 1);
    const FVM_Result result = fvm_value_string_bytes(&out, buffer.begin(), buffer.size());
    return fvm_native_result(context, result, &out);
}


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Result EventOperation::format_fields(FVM_Object &event, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = event.owner;
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = args[0];
    FVM_Result status = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<char> buffer;
    append(buffer, "[", 1);
    append(buffer, values[0].string, fvm_value_string_size(&values[0]));
    for (size_t i = 1; i < count; ++i)
    {
        values[0] = args[i];
        status = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
        if (status == FVM_OK)
        {
            status = frame_.access_late(object(&event), values[0], NULL, values[1]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        const bool quoted = values[1].type == FVM_VALUE_STRING;
        status = frame_.coerce_operand(values[1], StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
        append_field(buffer, values[0].string, fvm_value_string_size(&values[0]), values[1], quoted);
    }
    append(buffer, "]", 1);
    const FVM_Result result = fvm_value_string_bytes(&out, buffer.begin(), buffer.size());
    return fvm_native_result(context, result, &out);
}


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Result EventOperation::format_dispatcher(FVM_Object &receiver, FVM_Value &out)
{
    const FVM_Value value = object(&receiver);
    FVM_Value name;
    const FVM_Result status = object_class_name(frame_.script_, value, name);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<char> buffer;
    append(buffer, "[object ", sizeof("[object ") - 1);
    append(buffer, name.string, fvm_value_string_size(&name));
    append(buffer, "]", 1);
    const FVM_Result result = fvm_value_string_bytes(&out, buffer.begin(), buffer.size());
    return fvm_native_result(receiver.owner, result, &out);
}
