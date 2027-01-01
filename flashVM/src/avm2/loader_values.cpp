/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct and read AS3 Loader, URLRequest, LoaderInfo and event values.
 * RU: Создавать и читать значения AS3 Loader, URLRequest, LoaderInfo и событий.
 */
#include "native_library.hpp"
#include "library_values.hpp"
#include "domain_resource.hpp"
#include "payload_events.hpp"
#include "display_options.hpp"
#include "loader.hpp"
#include "loader_info.hpp"
#include "movie_security.hpp"
#include "url_request.hpp"
#include "event_members.hpp"
#include "fre_status.hpp"
#include "display_transform.hpp"
#include "abc_ids.h"
#include "bitmap.hpp"
#include "scalar_classes.hpp"
#include "vector_types.hpp"
#include "builtin_version.hpp"
#include "../swf/format_constants.h"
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
    {"frameConstructed", "FRAME_CONSTRUCTED"}, {"exitFrame", "EXIT_FRAME"}, {"soundComplete", "SOUND_COMPLETE"},
    {"connect", "CONNECT"}, {"close", "CLOSE"}, {"socketData", "SOCKET_DATA"}, {"securityError", "SECURITY_ERROR"},
    {"scroll", "SCROLL"}, {"render", "RENDER"}, {"cancel", "CANCEL"}, {"rightClick", "RIGHT_CLICK"},
    {"touchBegin", "TOUCH_BEGIN"}, {"touchEnd", "TOUCH_END"}, {"touchMove", "TOUCH_MOVE"}, {"touchTap", "TOUCH_TAP"},
    {"touchOver", "TOUCH_OVER"}, {"touchOut", "TOUCH_OUT"}, {"touchRollOver", "TOUCH_ROLL_OVER"}, {"touchRollOut", "TOUCH_ROLL_OUT"},
    {"gestureTwoFingerTap", "GESTURE_TWO_FINGER_TAP"}, {"gesturePan", "GESTURE_PAN"},
    {"gestureRotate", "GESTURE_ROTATE"}, {"gestureSwipe", "GESTURE_SWIPE"},
    {"gestureZoom", "GESTURE_ZOOM"}, {"gesturePressAndTap", "GESTURE_PRESS_AND_TAP"},
    {"middleMouseDown", "MIDDLE_MOUSE_DOWN"}, {"middleMouseUp", "MIDDLE_MOUSE_UP"}
}; /* Same order as LoaderEvent. */

const EventSpelling BaseEventConstants[] = {
    {"activate", "ACTIVATE"}, {"change", "CHANGE"},
    {"deactivate", "DEACTIVATE"}, {"fullScreen", "FULLSCREEN"}, {"id3", "ID3"},
    {"mouseLeave", "MOUSE_LEAVE"},
    {"select", "SELECT"}, {"tabChildrenChange", "TAB_CHILDREN_CHANGE"},
    {"tabEnabledChange", "TAB_ENABLED_CHANGE"}, {"tabIndexChange", "TAB_INDEX_CHANGE"}
}; /* Player 9 Event constants without a LoaderEvent identifier. */


/* EN: Return the concrete AS3 loader event class for an event identifier.
 * RU: Вернуть конкретный класс AS3 для идентификатора события. */
GlobalNative event_class(LoaderEvent event)
{
    if (event == LoadProgress || event == SocketData)
    {
        return NativeProgressEvent;
    }
    if ((event >= MouseDown && event <= MouseWheel) || (event >= MouseRollOut && event <= MouseDoubleClick) ||
        event == MouseRightClick || event == MouseMiddleDown || event == MouseMiddleUp)
    {
        return NativeMouseEvent;
    }
    if (event >= TouchBegin && event <= TouchRollOut)
    {
        return NativeTouchEvent;
    }
    if (event == GestureTwoFingerTap)
    {
        return NativeGestureEvent;
    }
    if (event >= GesturePan && event <= GestureZoom)
    {
        return NativeTransformGestureEvent;
    }
    if (event == GesturePressAndTap)
    {
        return NativePressAndTapGestureEvent;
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


/* EN: Read intrinsic LoaderInfo fields, checking media and publication first.
 * RU: Прочитать исходные поля LoaderInfo после проверки публикации и формата. */
FVM_Result read_loader_metadata(FVM_Object &info, const FVM_Value &name, FVM_Value &out)
{
    static const char *const names[] = {"width", "height", "frameRate", "swfVersion", "actionScriptVersion"};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        if (!load_name(name, names[i]))
        {
            continue;
        }
        if (!load_object(&info, InfoContent))
        {
            return raise_error(info.owner, NativeError, "LoaderInfo metadata is unavailable",
                               FVM_AVM2_LOADER_INFO_PENDING_ERROR);
        }
        if (InfoWidth + i >= InfoRate && load_slot(&info, InfoVersion).number == 0)
        {
            return raise_error(info.owner, NativeError, "LoaderInfo property requires a SWF",
                               FVM_AVM2_LOADER_INFO_IMAGE_ERROR);
        }
        out = load_slot(&info, InfoWidth + i);
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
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
    result = new_loader_info(context, clip, info);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope info_root(context, info);
    clip->resource_result.object->properties[LoaderInfoKey] = object(info);
    out = object(clip);
    return FVM_OK;
}


/* EN: Read immutable event data and live dispatch state.
 * RU: Прочитать неизменяемые данные события и текущее состояние доставки. */
FVM_Result read_event(FVM_Object *event, const FVM_Value &name, FVM_Value &out)
{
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
    return vector_class_id(id) || library_class(id) || id == NativeMath || id == NativeUtils3D ||
        id == NativeEndian || id == NativeObjectEncoding || id == NativePixelSnapping ||
        id == NativeEventPhase || id == NativeGesturePhase || option_class_name(id) ||
        text_option_class(id) || gradient_option_class(id) || filter_option_class(id) ||
        (id >= NativeEventDispatcher && id <= NativeProgressEvent) || core_class_type(id) != AnyType;
}


/* EN/RU: See loader.hpp. / См. loader.hpp. */
FVM_Result builtin_class(FVM_AVM2Movie &movie, GlobalNative id, FVM_Value &out)
{
    if (!builtin_class_defined(id) || !native_version_allowed(id, movie.swf_version, movie.api_profile))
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
    if (id == NativeLoaderInfo || id == NativeStage || id == NativeDisplayObject ||
        id == NativeDisplayContainer || id == NativeInteractiveObject || id == NativeGraphics)
    {
        return raise_error(script.context, NativeArgumentError, "Cannot instantiate this display class", 2012);
    }
    return id == NativeURLRequest ? construct_url_request(script.context, count, args, out) : FVM_UNSUPPORTED;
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
FVM_Result read_loader(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != context)
    {
        return FVM_NOT_FOUND;
    }
    if (receiver.object->resource_kind == FVM_RESOURCE_AVM2_EVENT_DISPATCHER &&
        load_name(name, "actionScriptData"))
    {
        return fvm_fre_proxy_script(context, receiver.object, 0, &out);
    }
    const FVM_Value *entry = fvm_fre_call_member(context,receiver,name);
    if (entry)
    {
        out = *entry;
        return FVM_OK;
    }
    FVM_Object *value = receiver.object;
    if (value->resource_kind == FVM_RESOURCE_AVM2_BUILTIN_CLASS)
    {
        const GlobalNative id = builtin_class_id(context, receiver);
        const LoaderEvent event = loader_event_id(name, true);
        if (event != LoadUnknown && id == event_class(event))
        {
            return event_string(context, out, loader_event_name(event));
        }
        if (id == NativeEvent)
        {
            for (size_t i = 0; i < sizeof(BaseEventConstants) / sizeof(*BaseEventConstants); ++i)
            {
                if (load_name(name, BaseEventConstants[i].constant))
                {
                    return event_string(context, out, BaseEventConstants[i].name);
                }
            }
        }
        return FVM_NOT_FOUND;
    }
    if (value->resource_kind == FVM_RESOURCE_AVM2_LOAD_EVENT)
    {
        return read_event(value, name, out);
    }
    if (value->resource_kind == FVM_RESOURCE_AVM2_URL_REQUEST)
    {
        return read_url_request(*value, name, out);
    }
    if (value->resource_kind == FVM_RESOURCE_AVM2_LOADER_INFO)
    {
        if (load_name(name, "applicationDomain"))
        {
            FVM_Object *content = load_object(value, InfoContent);
            const FVM_Result admission = check_display_script(context, content, FVM_AVM2_CROSS_APPLICATION_DOMAIN_ERROR);
            if (admission != FVM_OK)
            {
                return admission;
            }
            FVM_Object *child = 0;
            FVM_Object *domain = content && state(content, child) == FVM_OK ? fvm_avm2_bound_domain(child) : 0;
            if (domain)
            {
                return application_domain(*domain, out);
            }
            out = object(0);
        }
        else if (load_name(name, "loader"))
        {
            out = load_slot(value, InfoLoader);
        }
        else if (load_name(name, "content"))
        {
            const FVM_Result admission = check_display_script(context, load_object(value, InfoContent));
            if (admission == FVM_OK)
            {
                out = load_slot(value, InfoContent);
            }
            return admission;
        }
        else if (load_name(name, "url"))
        {
            out = load_slot(value, InfoURL);
        }
        else if (load_name(name, "loaderURL"))
        {
            out = load_slot(value, InfoLoaderURL);
        }
        else if (load_name(name, "bytesLoaded"))
        {
            out = load_slot(value, InfoBytes);
        }
        else if (load_name(name, "bytesTotal"))
        {
            out = load_slot(value, InfoBytesTotal);
        }
        else if (load_name(name, "contentType"))
        {
            out = load_slot(value, InfoType);
        }
        else if (load_name(name, "parameters"))
        {
            return read_loader_parameters(*value, out);
        }
        else if (load_name(name, "sharedEvents"))
        {
            return read_loader_shared_events(*value, out);
        }
        else
        {
            const FVM_Result relationship = read_loader_relationship(*value, name, out);
            return relationship == FVM_NOT_FOUND ? read_loader_metadata(*value, name, out) : relationship;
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
        const FVM_Result admission = check_display_script(context, load_object(info, InfoContent));
        if (admission == FVM_OK)
        {
            out = load_slot(info, InfoContent);
        }
        return admission;
    }
    else if (load_name(name, "loaderInfo"))
    {
        return read_display_loader_info(*value, out);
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
    if (receiver.type == FVM_VALUE_OBJECT && receiver.object && receiver.object->owner == context &&
        receiver.object->resource_kind == FVM_RESOURCE_AVM2_EVENT_DISPATCHER &&
        load_name(name, "actionScriptData"))
    {
        return fvm_fre_proxy_script(context, receiver.object, &value, 0);
    }
    if (loader_instance(context, EventType, receiver))
    {
        const FVM_Result result = payload_event_id(*receiver.object) != NoNative ?
            write_payload_event(*receiver.object, name, value) : write_input_event(*receiver.object, name, value);
        if (result == FVM_NOT_FOUND && event_native_member(event_native_receiver(context, receiver), name))
        {
            return raise_error(context, NativeReferenceError, "Cannot write read-only event property",
                FVM_AVM2_READ_ONLY_ERROR);
        }
        return result;
    }
    return loader_instance(context, URLRequestType, receiver) ?
        write_url_request(*receiver.object, name, value) : FVM_NOT_FOUND;
}
}
