/* Copyright (c) 2026 bhgv
 * EN: Implement AS3 scalar class calls and runtime type names.
 * RU: Реализовать вызовы скалярных классов AS3 и имена типов.
 */
#include "native_library.hpp"
#include "slot_records.hpp"
#include "payload_events.hpp"
#include "scalar_classes.hpp"
#include "vector_types.hpp"
#include "host_bindings.hpp"
#include "../core/runtime.hpp"
#include "../core/native_lease_internal.hpp"

namespace fvm_avm2
{


/* EN/RU: See scalar_classes.hpp. / См. scalar_classes.hpp. */
bool is_scalar_class(GlobalNative id)
{
    return id >= NativeBoolean && id <= NativeString;
}


/* EN/RU: See scalar_classes.hpp. / См. scalar_classes.hpp. */
bool is_native_reference_cast(GlobalNative id)
{
    switch (id)
    {
    case NativeDisplayObject:
    case NativeInteractiveObject:
    case NativeDisplayContainer:
    case NativeTextLine:
    case NativeShape:
    case NativeSprite:
    case NativeMovieClip:
    case NativeSimpleButton:
    case NativeBitmap:
    case NativeStage:
    case NativeLoader:
    case NativeTextField:
    case NativeProjection:
    case NativeMatrix3D:
    case NativeVector3D:
    case NativeURLVariables:
    case NativeIEventDispatcher:
        return true;
    default:
        return payload_event_class(id) || record_class(id) || library_reference(library_type(id));
    }
}


/* EN/RU: See scalar_classes.hpp. / См. scalar_classes.hpp. */
Type core_class_type(GlobalNative id)
{
    if (vector_type(id) != AnyType)
    {
        return vector_type(id);
    }
    if (is_scalar_class(id))
    {
        static const Type Types[] = {BooleanType, NumberType, IntType, UIntType, StringType};
        return Types[id - NativeBoolean];
    }
    if (id >= NativeBitmapFilter && id <= NativeDisplacementMapFilter)
    {
        return static_cast<Type>(BitmapFilterType + id - NativeBitmapFilter);
    }
    switch (id)
    {
    case NativeObject:
        return ObjectType;
    case NativeRef:
        return RefType;
    case NativeArray:
        return ArrayType;
    case NativeByteArray:
        return ByteArrayType;
    case NativeDataInput:
        return DataInputType;
    case NativeDataOutput:
        return DataOutputType;
    case NativeShape:
        return ShapeType;
    case NativeTextLine:
        return TextLineType;
    case NativeSprite:
        return SpriteType;
    case NativeMovieClip:
        return MovieClipType;
    case NativeSimpleButton:
        return SimpleButtonType;
    case NativeScene:
        return SceneType;
    case NativeFrameLabel:
        return FrameLabelType;
    case NativeStage:
        return StageType;
    case NativeIEventDispatcher:
        return EventDispatcherInterfaceType;
    case NativeURLVariables:
        return URLVariablesType;
    case NativeEventDispatcher:
        return EventDispatcherType;
    case NativeDisplayObject:
        return DisplayObjectType;
    case NativeDisplayContainer:
        return DisplayContainerType;
    case NativeLoader:
        return LoaderType;
    case NativeLoaderInfo:
        return LoaderInfoType;
    case NativeURLRequest:
        return URLRequestType;
    case NativeEvent:
        return EventType;
    case NativeIOErrorEvent:
        return IOErrorEventType;
    case NativeProgressEvent:
        return ProgressEventType;
    case NativeInteractiveObject:
        return InteractiveObjectType;
    case NativeTouchEvent:
        return TouchEventType;
    case NativeGestureEvent:
        return GestureEventType;
    case NativeTransformGestureEvent:
        return TransformGestureEventType;
    case NativePressAndTapGestureEvent:
        return PressAndTapGestureEventType;
    case NativeMouseEvent:
        return MouseEventType;
    case NativeKeyboardEvent:
        return KeyboardEventType;
    case NativeFocusEvent:
        return FocusEventType;
    case NativeXml:
        return XmlType;
    case NativeXmlList:
        return XmlListType;
    case NativeTimer:
        return TimerType;
    case NativeTimerEvent:
        return TimerEventType;
    case NativeBitmapData:
        return BitmapDataType;
    case NativeBitmap:
        return BitmapType;
    case NativeBitmapDrawable:
        return BitmapDrawableType;
    case NativePoint:
        return PointType;
    case NativeRectangle:
        return RectangleType;
    case NativeTextField:
        return TextFieldType;
    case NativeTextFormat:
        return TextFormatType;
    case NativeFont:
        return FontType;
    case NativeGraphics:
        return GraphicsType;
    case NativeVector3D:
        return Vector3DType;
    case NativeProjection:
        return ProjectionType;
    case NativeMatrix3D:
        return Matrix3DType;
    case NativeMatrix:
        return MatrixType;
    case NativeColorTransform:
        return ColorTransformType;
    case NativeTransform:
        return TransformType;
    case NativeDate:
        return DateType;
    case NativeRegExp:
        return RegExpType;
    case NativeFunction:
        return FunctionType;
    case NativeClass:
        return ClassType;
    default:
    {
        const Type library = library_type(id);
        return payload_event_class(id) ? payload_event_type(id) : record_class(id) ? record_type(id) :
            library != AnyType ? library : error_type(id);
    }
    }
}


/* EN/RU: See scalar_classes.hpp. / См. scalar_classes.hpp. */
FVM_Result scalar_class_default(Type type, FVM_Value &out)
{
    if (type == StringType)
    {
        return fvm_value_string(&out, "");
    }
    if (type == BooleanType)
    {
        fvm_value_boolean(&out, false);
    }
    else
    {
        fvm_value_number(&out, 0);
    }
    return FVM_OK;
}


/* EN/RU: See scalar_classes.hpp. / См. scalar_classes.hpp. */
const char *value_type_name(const FVM_Value &value)
{
    switch (value.type)
    {
    case FVM_VALUE_UNDEFINED:
        return "undefined";
    case FVM_VALUE_BOOLEAN:
        return "boolean";
    case FVM_VALUE_NUMBER:
        return "number";
    case FVM_VALUE_STRING:
        return "string";
    case FVM_VALUE_OBJECT:
        return value.object && (value.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION ||
            fvm_native_lease_function(value.object)) ? "function" : "object";
    default:
        return "object";
    }
}
}
