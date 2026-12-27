/* Copyright (c) 2026 bhgv
 * EN: Coerce AVM2 primitives using the shared value layer and 32-bit rules.
 * RU: Преобразовать скаляры AVM2 через общий слой значений и 32-битные правила.
 */
#include "native_library.hpp"
#include "types.hpp"
#include "vector_value.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "instance.hpp"
#include "domain_resource.hpp"
#include "class_layout.hpp"
#include "foreign_interfaces.hpp"
#include "../core/numeric_words.hpp"
#include "../core/runtime.hpp"
#include "flashvm/execution.h"
#include "flashvm/standard.h"
#include <limits>

namespace fvm_avm2
{

/* [GC:] EN: Test a borrowed class identity in its own live movie domain.
 * RU: Проверить заимствованный объект класса в его живом домене фильма. */
static bool class_value(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *object = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    if (!object || object->owner != context)
    {
        return false;
    }
    if (builtin_class_id(context, value) != NoNative || installed_extension_class(context, object) != NoNative)
    {
        return true;
    }
    const FVM_AVM2Movie *domain = object->resource_kind == FVM_RESOURCE_AVM2_CLASS &&
        object->resource_result.type == FVM_VALUE_OBJECT ?
        fvm_avm2_domain_plan(object->resource_result.object) : 0;
    return domain && class_index(*domain, value) != FVM_AVM2_NO_CLASS;
}


/* EN/RU: See types.hpp. / См. types.hpp. */
void default_value(Type type, FVM_Value &out)
{
    fvm_value_undefined(&out);
    if (is_error_type(type) || appended_payload_event_type(type) || library_reference(type) || vector_instance_type(type))
    {
        out.type = FVM_VALUE_NULL;
        return;
    }
    switch (type)
    {
    case IntType:
    case UIntType:
        fvm_value_number(&out, 0);
        break;
    case NumberType:
        fvm_value_number(&out, std::numeric_limits<double>::quiet_NaN());
        break;
    case BooleanType:
        fvm_value_boolean(&out, 0);
        break;
    case ObjectType:
    case BitmapFilterType:
    case BlurFilterType:
    case ColorMatrixFilterType:
    case DropShadowFilterType:
    case GlowFilterType:
    case BevelFilterType:
    case GradientGlowFilterType:
    case GradientBevelFilterType:
    case ConvolutionFilterType:
    case DisplacementMapFilterType:
    case ArrayType:
    case DateType:
    case RegExpType:
    case ByteArrayType:
    case DataInputType:
    case DataOutputType:
    case StringType:
    case ChannelType:
    case MutexType:
    case TableType:
    case TaskType:
    case TaskResultType:
    case RefType:
    case FunctionType:
    case ClassType:
    case DisplayObjectType:
    case DisplayContainerType:
    case TextLineType:
    case ShapeType:
    case SpriteType:
    case MovieClipType:
    case SimpleButtonType:
    case GraphicsType:
    case ProjectionType:
    case Matrix3DType:
    case Vector3DType:
    case MatrixType:
    case ColorTransformType:
    case TransformType:
    case LoaderType:
    case LoaderInfoType:
    case URLRequestType:
    case EventType:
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
    case URLVariablesType:
    case EventDispatcherInterfaceType:
    case IOErrorEventType:
    case ProgressEventType:
    case ClassInstanceType:
    case ApplicationClassType:
    case SceneType:
    case FrameLabelType:
    case StageType:
    case EventDispatcherType:
    case InteractiveObjectType:
    case GestureEventType:
    case TransformGestureEventType:
    case PressAndTapGestureEventType:
    case TouchEventType:
    case MouseEventType:
    case KeyboardEventType:
    case TimerType:
    case TimerEventType:
    case BitmapDataType:
    case BitmapType:
    case BitmapDrawableType:
    case PointType:
    case RectangleType:
    case TextFieldType:
    case TextFormatType:
    case FontType:
    case FocusEventType:
    case XmlType:
    case XmlListType:
        out.type = FVM_VALUE_NULL;
        break;
    default:
        break;
    }
}


/* EN/RU: See types.hpp. / См. types.hpp. */
bool matches_type(const FVM_AVM2Movie &movie, const FVM_Value &value, Type type, size_t klass)
{
    if (vector_instance_type(type))
    {
        const VectorValue *vector = vector_value(movie.owner, value);
        return vector && vector->type == type;
    }
    if (library_reference(type))
    {
        return library_instance(movie.owner, value, type);
    }
    switch (type)
    {
    case AnyType:
        return true;
    case VoidType:
        return false;
    case ObjectType:
        return value.type != FVM_VALUE_NULL && value.type != FVM_VALUE_UNDEFINED;
    case BooleanType:
        return value.type == FVM_VALUE_BOOLEAN;
    case StringType:
        return value.type == FVM_VALUE_STRING;
    case NumberType:
        return value.type == FVM_VALUE_NUMBER;
    case IntType:
        return value.type == FVM_VALUE_NUMBER && value.number == fvm_numeric_signed_word(fvm_numeric_word(value.number));
    case UIntType:
        return value.type == FVM_VALUE_NUMBER && value.number == static_cast<double>(fvm_numeric_word(value.number));
    case ClassInstanceType:
        return matches_authored_type(movie, value, klass);
    case ClassType:
        return class_value(movie.owner, value);
    case FunctionType:
    case DateType:
    case RegExpType:
    case ByteArrayType:
    case DataInputType:
    case DataOutputType:
    case DisplayObjectType:
    case DisplayContainerType:
    case TextLineType:
    case ShapeType:
    case SpriteType:
    case MovieClipType:
    case SimpleButtonType:
    case GraphicsType:
    case ProjectionType:
    case Matrix3DType:
    case Vector3DType:
    case MatrixType:
    case ColorTransformType:
    case TransformType:
    case LoaderType:
    case LoaderInfoType:
    case URLRequestType:
    case EventType:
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
    case URLVariablesType:
    case EventDispatcherInterfaceType:
    case IOErrorEventType:
    case ProgressEventType:
    case SceneType:
    case FrameLabelType:
    case StageType:
    case EventDispatcherType:
    case InteractiveObjectType:
    case GestureEventType:
    case TransformGestureEventType:
    case PressAndTapGestureEventType:
    case TouchEventType:
    case MouseEventType:
    case KeyboardEventType:
    case TimerType:
    case TimerEventType:
    case BitmapDataType:
    case BitmapType:
    case BitmapDrawableType:
    case PointType:
    case RectangleType:
    case TextFieldType:
    case TextFormatType:
    case FontType:
    case FocusEventType:
    case XmlType:
    case XmlListType:
        return loader_instance(movie.owner, type, value);
    default:
        return appended_payload_event_type(type) ? loader_instance(movie.owner, type, value) : native_instance(movie.owner, type, value);
    }
}


/* EN/RU: See types.hpp. / См. types.hpp. */
FVM_Result coerce(FVM_Context *context, FVM_Value &value, Type type, bool convert_string)
{
    if (vector_instance_type(type))
    {
        if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
        {
            default_value(type, value);
            return FVM_OK;
        }
        const VectorValue *vector = vector_value(context, value);
        return vector && vector->type == type ? FVM_OK : FVM_ERROR;
    }
    if (library_reference(type))
    {
        if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
        {
            default_value(type, value);
            return FVM_OK;
        }
        return library_instance(context, value, type) ? FVM_OK : FVM_ERROR;
    }
    if (is_error_type(type) || appended_payload_event_type(type))
    {
        if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
        {
            default_value(type, value);
            return FVM_OK;
        }
        return (appended_payload_event_type(type) ? loader_instance(context, type, value) : native_instance(context, type, value)) ? FVM_OK : FVM_ERROR;
    }
    switch (type)
    {
    case AnyType:
        return FVM_OK;
    case ObjectType:
        if (value.type == FVM_VALUE_UNDEFINED)
        {
            value.type = FVM_VALUE_NULL;
        }
        return FVM_OK;
    case ClassType:
        if (value.type == FVM_VALUE_UNDEFINED || value.type == FVM_VALUE_NULL)
        {
            default_value(type, value);
            return FVM_OK;
        }
        return class_value(context, value) ? FVM_OK : FVM_ERROR;
    case BitmapFilterType:
    case BlurFilterType:
    case ColorMatrixFilterType:
    case DropShadowFilterType:
    case GlowFilterType:
    case BevelFilterType:
    case GradientGlowFilterType:
    case GradientBevelFilterType:
    case ConvolutionFilterType:
    case DisplacementMapFilterType:
    case ArrayType:
    case ChannelType:
    case MutexType:
    case TableType:
    case TaskType:
    case TaskResultType:
    case RefType:
        if (value.type == FVM_VALUE_UNDEFINED || value.type == FVM_VALUE_NULL)
        {
            default_value(type, value);
            return FVM_OK;
        }
        return native_instance(context, type, value) ? FVM_OK : FVM_ERROR;
    case FunctionType:
    case DateType:
    case RegExpType:
    case ByteArrayType:
    case DataInputType:
    case DataOutputType:
    case DisplayObjectType:
    case DisplayContainerType:
    case TextLineType:
    case ShapeType:
    case SpriteType:
    case MovieClipType:
    case SimpleButtonType:
    case GraphicsType:
    case ProjectionType:
    case Matrix3DType:
    case Vector3DType:
    case MatrixType:
    case ColorTransformType:
    case TransformType:
    case LoaderType:
    case LoaderInfoType:
    case URLRequestType:
    case EventType:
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
    case URLVariablesType:
    case EventDispatcherInterfaceType:
    case IOErrorEventType:
    case ProgressEventType:
    case SceneType:
    case FrameLabelType:
    case StageType:
    case EventDispatcherType:
    case InteractiveObjectType:
    case GestureEventType:
    case TransformGestureEventType:
    case PressAndTapGestureEventType:
    case TouchEventType:
    case MouseEventType:
    case KeyboardEventType:
    case TimerType:
    case TimerEventType:
    case BitmapDataType:
    case BitmapType:
    case BitmapDrawableType:
    case PointType:
    case RectangleType:
    case TextFieldType:
    case TextFormatType:
    case FontType:
    case FocusEventType:
    case XmlType:
    case XmlListType:
        if (value.type == FVM_VALUE_UNDEFINED || value.type == FVM_VALUE_NULL)
        {
            default_value(type, value);
            return FVM_OK;
        }
        return loader_instance(context, type, value) ? FVM_OK : FVM_ERROR;
    case VoidType:
        fvm_value_undefined(&value);
        return FVM_OK;
    case BooleanType:
        return fvm_exec_to_boolean(context, &value, &value);
    case StringType:
        if (!convert_string && (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED))
        {
            default_value(StringType, value);
            return FVM_OK;
        }
        if (value.type == FVM_VALUE_STRING)
        {
            return FVM_OK;
        }
        if (value.type == FVM_VALUE_OBJECT)
        {
            return FVM_UNSUPPORTED;
        }
        return fvm_value_to_string(context, &value, &value);
    default:
        if (value.type == FVM_VALUE_OBJECT)
        {
            return FVM_UNSUPPORTED;
        }
        double number;
        const FVM_Result result = fvm_value_to_number(context, &value, &number);
        if (result != FVM_OK)
        {
            return result;
        }
        if (type != NumberType)
        {
            const unsigned long word = fvm_numeric_word(number);
            number = type == IntType ? fvm_numeric_signed_word(word) : (double)word;
        }
        fvm_value_number(&value, number);
        return FVM_OK;
    }
}

}
