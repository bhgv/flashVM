/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct and read AS3 Loader, URLRequest, LoaderInfo and event values.
 * RU: Создавать и читать значения AS3 Loader, URLRequest, LoaderInfo и событий.
 */
#include "payload_events.hpp"
#include "display_options.hpp"
#include "loader.hpp"
#include "display_transform.hpp"
#include "abc_ids.h"
#include "bitmap.hpp"
#include "scalar_classes.hpp"
#include "../standard/date_calendar.hpp"
#include "loader_state.hpp"
#include "host_bindings.hpp"
#include "activation.hpp"
#include "graphics.hpp"
#include "filters.hpp"
#include "graphics_gradient.hpp"
#include "input_events.hpp"
#include "stage.hpp"
#include "text_field.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_construction.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
const char LoaderInfoKey[] = "__avm2_loader_info";
const char ContentInfoKey[] = "__avm2_content_info";

namespace
{
const char URLKey[] = "url"; /* Counted string managed by the regular VM value layer. */
const unsigned long ClassIdSlot = 0; /* Exact identity inside a built-in class token. */

struct EventSpelling
{
    const char *name;     /* Runtime event spelling. */
    const char *constant; /* Static class member spelling. */
};

const EventSpelling Events[] = {
    {"open", "OPEN"}, {"progress", "PROGRESS"}, {"init", "INIT"}, {"complete", "COMPLETE"},
    {"ioError", "IO_ERROR"}, {"unload", "UNLOAD"}, {"enterFrame", "ENTER_FRAME"}, {"resize", "RESIZE"},
    {"added", "ADDED"}, {"removed", "REMOVED"}, {"addedToStage", "ADDED_TO_STAGE"},
    {"removedFromStage", "REMOVED_FROM_STAGE"}, {"mouseDown", "MOUSE_DOWN"}, {"mouseUp", "MOUSE_UP"},
    {"mouseMove", "MOUSE_MOVE"}, {"click", "CLICK"}, {"mouseOver", "MOUSE_OVER"}, {"mouseOut", "MOUSE_OUT"},
    {"mouseWheel", "MOUSE_WHEEL"}, {"keyDown", "KEY_DOWN"}, {"keyUp", "KEY_UP"},
    {"timer", "TIMER"}, {"timerComplete", "TIMER_COMPLETE"},
    {"focusIn", "FOCUS_IN"}, {"focusOut", "FOCUS_OUT"},
    {"keyFocusChange", "KEY_FOCUS_CHANGE"}, {"mouseFocusChange", "MOUSE_FOCUS_CHANGE"},
    {"rollOut", "ROLL_OUT"}, {"rollOver", "ROLL_OVER"}, {"doubleClick", "DOUBLE_CLICK"},
    {"frameConstructed", "FRAME_CONSTRUCTED"}, {"exitFrame", "EXIT_FRAME"}
}; /* Same order as LoaderEvent. */


/* EN: Return the concrete AS3 loader event class for an event identifier.
 * RU: Вернуть конкретный класс AS3 для идентификатора события. */
GlobalNative event_class(LoaderEvent event)
{
    if (event == LoadProgress)
    {
        return NativeProgressEvent;
    }
    if ((event >= MouseDown && event <= MouseWheel) || (event >= MouseRollOut && event <= MouseDoubleClick))
    {
        return NativeMouseEvent;
    }
    if (event == KeyDown || event == KeyUp)
    {
        return NativeKeyboardEvent;
    }
    if (event == TimerTick || event == TimerComplete)
    {
        return NativeTimerEvent;
    }
    if (event >= FocusIn && event <= MouseFocusChange)
    {
        return NativeFocusEvent;
    }
    return event == LoadError ? NativeIOErrorEvent : NativeEvent;
}


/* [GC:] EN: Copy text to the VM's managed string pool before publishing it.
 * RU: Перед публикацией скопировать строку в управляемый пул VM. */
FVM_Result event_string(FVM_Context *context, FVM_Value &out, const char *text)
{
    return fvm_native_result(context, fvm_value_string(&out, text), &out);
}


/* [GC:] EN: Store a coerced URL on a rooted request using ordinary string ownership.
 * RU: Хранить преобразованный адрес у удерживаемого запроса по обычным правилам владения строками. */
FVM_Result set_url(FVM_Context *context, FVM_Object *request, const FVM_Value &value)
{
    FVM_Value url = value;
    const FVM_Result result = coerce(context, url, StringType);
    return result == FVM_OK ? fvm_object_set(context, request, URLKey, &url) : result;
}


/* [GC:] EN: Make a native shell and its stable LoaderInfo with initialized managed slots.
 * RU: Создать нативный контейнер и постоянный LoaderInfo с начальными слотами. */
FVM_Result new_loader(Script &script, FVM_Value &out)
{
    FVM_Context *context = script.context;
    FVM_Object *clip = 0;
    FVM_Result result = fvm_movieclip_create_symbol(context, script.movie.library, 0, &clip);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, clip);
    FVM_Object *info = 0;
    result = fvm_object_create(context, &info);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope info_root(context, info);
    FVM_Object *listeners = 0;
    result = fvm_object_create(context, &listeners);
    if (result != FVM_OK)
    {
        return result;
    }
    info->resource_kind = FVM_RESOURCE_AVM2_LOADER_INFO;
    info->indexed[InfoLoader] = object(clip);
    info->indexed[InfoContent] = object(0);
    info->indexed[InfoJob] = object(0);
    info->indexed[InfoListeners] = object(listeners);
    info->indexed[InfoSequence] = number(0);
    info->indexed[InfoURL] = object(0);
    info->indexed[InfoBytes] = number(0);
    info->indexed[InfoType] = object(0);
    clip->resource_result.object->properties[LoaderInfoKey] = object(info);
    out = object(clip);
    return FVM_OK;
}


/* EN: Read immutable event data and live dispatch state.
 * RU: Прочитать неизменяемые данные события и текущее состояние доставки. */
FVM_Result read_event(FVM_Object *event, const FVM_Value &name, FVM_Value &out)
{
    const LoaderEvent id = static_cast<LoaderEvent>(load_slot(event, EventId).number);
    if (load_name(name, "type"))
    {
        out = load_slot(event, EventName);
    }
    else if (load_name(name, "target") || load_name(name, "currentTarget"))
    {
        out = load_slot(event, load_name(name, "target") ? EventTarget : EventCurrent);
    }
    else if (load_name(name, "bubbles") || load_name(name, "cancelable"))
    {
        const unsigned int flag = load_name(name, "bubbles") ? FVM_AVM2_EVENT_BUBBLES : FVM_AVM2_EVENT_CANCELABLE;
        fvm_value_boolean(&out, event_flags(*event) & flag);
    }
    else if (load_name(name, "eventPhase"))
    {
        out = load_slot(event, EventPhase);
    }
    else if (id == LoadProgress && (load_name(name, "bytesLoaded") || load_name(name, "bytesTotal")))
    {
        out = load_slot(event, EventBytes);
    }
    else
    {
        return payload_event_id(*event) != NoNative ?
            read_payload_event(*event, name, out) : read_input_event(*event, name, out);
    }
    return FVM_OK;
}
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
LoaderEvent loader_event_id(const FVM_Value &name, bool constant)
{
    for (size_t i = 0; i < sizeof(Events) / sizeof(Events[0]); ++i)
    {
        if (load_name(name, constant ? Events[i].constant : Events[i].name))
        {
            return static_cast<LoaderEvent>(i);
        }
    }
    return LoadUnknown;
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
const char *loader_event_name(LoaderEvent event)
{
    return event < LoadUnknown ? Events[event].name : "";
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
bool builtin_class_defined(GlobalNative id)
{
    return id == NativeMath || id == NativeEndian || id == NativeObjectEncoding || id == NativePixelSnapping ||
        id == NativeEventPhase || option_class_name(id) ||
        text_option_class(id) || gradient_option_class(id) || filter_option_class(id) ||
        (id >= NativeEventDispatcher && id <= NativeProgressEvent) || core_class_type(id) != AnyType;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
FVM_Result builtin_class(FVM_AVM2Movie &movie, GlobalNative id, FVM_Value &out)
{
    if (!builtin_class_defined(id))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value current = load_slot(movie.resource, id);
    if (current.type != FVM_VALUE_OBJECT)
    {
        FVM_Object *value = 0;
        const FVM_Result result = fvm_object_create(movie.owner, &value);
        if (result != FVM_OK)
        {
            return result;
        }
        value->resource_kind = FVM_RESOURCE_AVM2_BUILTIN_CLASS;
        value->indexed[ClassIdSlot] = number(id);
        current = object(value);
        movie.resource->indexed[id] = current;
    }
    out = current;
    return FVM_OK;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
GlobalNative builtin_class_id(FVM_Context *context, const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context ||
        value.object->resource_kind != FVM_RESOURCE_AVM2_BUILTIN_CLASS)
    {
        return NoNative;
    }
    return static_cast<GlobalNative>(load_slot(value.object, ClassIdSlot).number);
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
FVM_Result construct_loader(Script &script, GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (id == NativeLoader)
    {
        return count == 0 ? new_loader(script, out) : FVM_INVALID_ARGUMENT;
    }
    if (id != NativeURLRequest || count > 1)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Context *context = script.context;
    FVM_Object *request = 0;
    FVM_Result result = fvm_object_create(context, &request);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, request);
    request->resource_kind = FVM_RESOURCE_AVM2_URL_REQUEST;
    result = set_url(context, request, count ? args[0] : object(0));
    if (result == FVM_OK)
    {
        out = object(request);
    }
    return result;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
FVM_Object *loader_info(FVM_Object *clip)
{
    FVM_Object *state_object = 0, *info = 0;
    if (state(clip, state_object) != FVM_OK || private_object(state_object, LoaderInfoKey, info) != FVM_OK ||
        info->resource_kind != FVM_RESOURCE_AVM2_LOADER_INFO || load_object(info, InfoLoader) != clip)
    {
        return 0;
    }
    return info;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
bool loader_instance(FVM_Context *context, Type type, const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context)
    {
        return false;
    }
    FVM_Object *object = value.object;
    const int kind = object->resource_kind;
    switch (type)
    {
    case FunctionType:
        return kind == FVM_RESOURCE_AVM2_FUNCTION;
    case DateType:
        return fvm_date_calendar::native(context, value) != 0;
    case RegExpType:
        return kind == FVM_RESOURCE_AVM2_REGEXP;
    case ByteArrayType:
    case DataInputType:
    case DataOutputType:
        return kind == FVM_RESOURCE_AVM2_BYTE_ARRAY;
    case DisplayObjectType:
    {
        FVM_Object *data = 0;
        return is_stage(context, value) || state(object, data) == FVM_OK;
    }
    case DisplayContainerType:
        return is_stage(context, value) || display_matches(object, type);
    case ShapeType:
    case BitmapType:
    case TextFieldType:
    case SpriteType:
    case MovieClipType:
    case SimpleButtonType:
        return display_matches(object, type);
    case TextFormatType:
        return kind == FVM_RESOURCE_TEXT_FORMAT;
    case FontType:
        return kind == FVM_RESOURCE_AVM2_FONT;
    case BitmapDataType:
    case PointType:
    case RectangleType:
    case ColorTransformType:
        return bitmap_value_type(context, value) == type;
    case BitmapDrawableType:
        return bitmap_value_type(context, value) == BitmapDataType || loader_instance(context, DisplayObjectType, value);
    case SceneType:
        return kind == FVM_RESOURCE_AVM2_SCENE;
    case FrameLabelType:
        return kind == FVM_RESOURCE_AVM2_FRAME_LABEL;
    case StageType:
        return is_stage(context, value);
    case InteractiveObjectType:
        return is_stage(context, value) || display_matches(object, InteractiveObjectType);
    case EventDispatcherType:
        return kind == FVM_RESOURCE_AVM2_EVENT_DISPATCHER || kind == FVM_RESOURCE_AVM2_LOADER_INFO ||
            kind == FVM_RESOURCE_AVM2_TIMER || loader_instance(context, DisplayObjectType, value);
    case GraphicsType:
        return graphics_owner(context, value) != 0;
    case MatrixType:
        return kind == FVM_RESOURCE_AVM2_MATRIX;
    case TransformType:
        return transform_target(context, value) != 0;
    case LoaderType:
        return loader_info(object) != 0;
    case LoaderInfoType:
        return kind == FVM_RESOURCE_AVM2_LOADER_INFO;
    case URLRequestType:
        return kind == FVM_RESOURCE_AVM2_URL_REQUEST;
    case EventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT;
    case MouseEventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT && load_slot(object, EventClass).number == NativeMouseEvent;
    case KeyboardEventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT && load_slot(object, EventClass).number == NativeKeyboardEvent;
    case FocusEventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT && load_slot(object, EventClass).number == NativeFocusEvent;
    case XmlType:
        return kind == FVM_RESOURCE_AVM2_XML;
    case XmlListType:
        return kind == FVM_RESOURCE_AVM2_XML_LIST;
    case TimerType:
        return kind == FVM_RESOURCE_AVM2_TIMER;
    case TimerEventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT && load_slot(object, EventClass).number == NativeTimerEvent;
    case ProgressEventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT && load_slot(object, EventId).number == LoadProgress;
    case IOErrorEventType:
    case TextEventType:
    case ErrorEventType:
    case SecurityErrorEventType:
    case DataEventType:
    case ActivityEventType:
    case FullScreenEventType:
    case HTTPStatusEventType:
    case StatusEventType:
        return payload_event_matches(*object, type);
    default:
        return false;
    }
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
FVM_Result read_loader(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != context)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *value = receiver.object;
    if (value->resource_kind == FVM_RESOURCE_AVM2_BUILTIN_CLASS)
    {
        const LoaderEvent event = loader_event_id(name, true);
        return event != LoadUnknown && builtin_class_id(context, receiver) == event_class(event) ?
            event_string(context, out, loader_event_name(event)) : FVM_NOT_FOUND;
    }
    if (value->resource_kind == FVM_RESOURCE_AVM2_LOAD_EVENT)
    {
        return read_event(value, name, out);
    }
    if (value->resource_kind == FVM_RESOURCE_AVM2_URL_REQUEST && load_name(name, "url"))
    {
        return field(value, URLKey, out);
    }
    if (value->resource_kind == FVM_RESOURCE_AVM2_LOADER_INFO)
    {
        if (load_name(name, "loader"))
        {
            out = load_slot(value, InfoLoader);
        }
        else if (load_name(name, "content"))
        {
            out = load_slot(value, InfoContent);
        }
        else if (load_name(name, "url"))
        {
            out = load_slot(value, InfoURL);
        }
        else if (load_name(name, "bytesLoaded") || load_name(name, "bytesTotal"))
        {
            out = load_slot(value, InfoBytes);
        }
        else if (load_name(name, "contentType"))
        {
            out = load_slot(value, InfoType);
        }
        else
        {
            return FVM_NOT_FOUND;
        }
        return FVM_OK;
    }
    FVM_Object *info = loader_info(value);
    if (info && load_name(name, "contentLoaderInfo"))
    {
        out = object(info);
    }
    else if (info && load_name(name, "content"))
    {
        out = load_slot(info, InfoContent);
    }
    else if (load_name(name, "loaderInfo"))
    {
        FVM_Object *data = 0;
        if (state(value, data) != FVM_OK)
        {
            return FVM_NOT_FOUND;
        }
        out = private_object(data, ContentInfoKey, info) == FVM_OK ? object(info) : object(0);
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
FVM_Result write_loader(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name,
                        const FVM_Value &value)
{
    if (loader_instance(context, EventType, receiver))
    {
        return payload_event_id(*receiver.object) != NoNative ?
            write_payload_event(*receiver.object, name, value) : write_input_event(*receiver.object, name, value);
    }
    if (!loader_instance(context, URLRequestType, receiver) || !load_name(name, "url"))
    {
        return FVM_NOT_FOUND;
    }
    return set_url(context, receiver.object, value);
}
}
