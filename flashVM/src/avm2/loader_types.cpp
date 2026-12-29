/* Copyright (c) 2026 bhgv
 * EN: Match owner-local AVM2 values against native Loader, display and event types.
 * RU: Сопоставлять значения своего контекста AVM2 с типами Loader, сцены и событий.
 */
#include "native_library.hpp"
#include "bitmap.hpp"
#include "display_transform.hpp"
#include "graphics.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "payload_events.hpp"
#include "slot_records.hpp"
#include "stage.hpp"
#include "url_variables.hpp"
#include "../standard/date_calendar.hpp"
#include "../core/native_lease_internal.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;

/* EN/RU: See loader.hpp. / См. loader.hpp. */
bool loader_instance(FVM_Context *context, Type type, const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context)
    {
        return false;
    }
    FVM_Object *object = value.object;
    const int kind = object->resource_kind;
    if (library_reference(type))
    {
        return library_instance(context, value, type);
    }
    switch (type)
    {
    case FunctionType:
        return kind == FVM_RESOURCE_AVM2_FUNCTION || fvm_native_lease_function(object);
    case DateType:
        return fvm_date_calendar::native(context, value) != 0;
    case RegExpType:
        return kind == FVM_RESOURCE_AVM2_REGEXP;
    case DataInputType:
        return kind == FVM_RESOURCE_AVM2_BYTE_ARRAY || library_value_id(context, value) == NativeURLStream ||
            (library_value_id(context, value) == NativeObjectInput || library_value_id(context, value) == NativeSocket);
    case DataOutputType:
        return kind == FVM_RESOURCE_AVM2_BYTE_ARRAY || library_value_id(context, value) == NativeObjectOutput ||
            library_value_id(context, value) == NativeSocket;
    case ByteArrayType:
        return kind == FVM_RESOURCE_AVM2_BYTE_ARRAY;
    case DisplayObjectType:
    {
        FVM_Object *data = 0;
        return is_stage(context, value) || state(object, data) == FVM_OK;
    }
    case DisplayContainerType:
        return is_stage(context, value) || display_matches(object, type);
    case TextLineType:
    case ShapeType:
    case BitmapType:
    case TextFieldType:
    case SpriteType:
    case MovieClipType:
    case SimpleButtonType:
        return display_matches(object, type);
    case TextFormatType:
        return kind == FVM_RESOURCE_TEXT_FORMAT;
    case AccessibilityPropertiesType:
    case ID3InfoType:
    case SoundLoaderContextType:
    case SoundTransformType:
    case URLRequestHeaderType:
    case FileFilterType:
    case PrintJobOptionsType:
    case TextLineMetricsType:
    case CSMSettingsType:
    case TextExtentType:
    case TextRunType:
    case ContextMenuBuiltInItemsType:
    case XMLTagType:
    case ContextMenuItemType:
        return record_type(record_value_id(context, value)) == type;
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
    case EventDispatcherInterfaceType:
        return kind == FVM_RESOURCE_AVM2_EVENT_DISPATCHER || kind == FVM_RESOURCE_AVM2_LOADER_INFO ||
            kind == FVM_RESOURCE_AVM2_TIMER || record_value_id(context, value) == NativeContextMenuItem ||
            library_base(library_value_id(context, value)) == NativeEventDispatcher ||
            library_instance(context, value, TextureBaseType) ||
            loader_instance(context, DisplayObjectType, value);
    case GraphicsType:
        return graphics_owner(context, value) != 0;
    case ProjectionType:
        return kind == FVM_RESOURCE_AVM2_PROJECTION;
    case Matrix3DType:
        return kind == FVM_RESOURCE_AVM2_MATRIX3D;
    case Vector3DType:
        return kind == FVM_RESOURCE_AVM2_VECTOR3D;
    case MatrixType:
        return kind == FVM_RESOURCE_AVM2_MATRIX;
    case TransformType:
        return transform_target(context, value) != 0;
    case LoaderType:
        return loader_info(object) != 0;
    case LoaderInfoType:
        return kind == FVM_RESOURCE_AVM2_LOADER_INFO;
    case URLVariablesType:
        return url_variables(context, value);
    case URLRequestType:
        return kind == FVM_RESOURCE_AVM2_URL_REQUEST;
    case EventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT;
    case GestureEventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT &&
            (load_slot(object, EventClass).number == NativeGestureEvent ||
             load_slot(object, EventClass).number == NativeTransformGestureEvent ||
             load_slot(object, EventClass).number == NativePressAndTapGestureEvent);
    case TransformGestureEventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT && load_slot(object, EventClass).number == NativeTransformGestureEvent;
    case PressAndTapGestureEventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT && load_slot(object, EventClass).number == NativePressAndTapGestureEvent;
    case TouchEventType:
        return kind == FVM_RESOURCE_AVM2_LOAD_EVENT && load_slot(object, EventClass).number == NativeTouchEvent;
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
    case IOErrorEventType:
    case TextEventType:
    case ErrorEventType:
    case SecurityErrorEventType:
    case DataEventType:
    case ActivityEventType:
    case FullScreenEventType:
    case HTTPStatusEventType:
    case StatusEventType:
    case AsyncErrorEventType:
    case ContextMenuEventType:
    case IMEEventType:
    case NetFilterEventType:
    case NetStatusEventType:
    case SyncEventType:
    case SampleDataEventType:
    case ShaderEventType:
    case StageVideoAvailabilityEventType:
    case StageVideoEventType:
    case OutputProgressEventType:
    case GameInputEventType:
    case AudioOutputChangeEventType:
    case PermissionEventType:
        return payload_event_matches(*object, type);
    default:
        return false;
    }
}


}
