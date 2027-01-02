/* Copyright (c) 2026 bhgv
 * EN: Resolve exact builtin class names from ABC namespaces.
 * RU: Разрешать точные имена встроенных классов из пространств ABC.
 */
#include "../core/native_extension_namespace.h"
#include "native_library.hpp"
#include "uri_utilities.hpp"
#include "display_options.hpp"
#include "builtin_names.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "reflection.hpp"
#include "global_number.hpp"
#include "timer.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* EN: Compare text with a terminated identifier of a known length.
 * RU: Сравнить text с идентификатором name известной длины. */
bool matches(const FVM_Value &text, const char *name, size_t size)
{
    return fvm_value_string_size(&text) == size && std::memcmp(text.string, name, size) == 0;
}
}


/* EN: Classify namespace kind and URI for the exact built-in packages.
 * RU: Сопоставить тип и URI пространства с поддерживаемыми пакетами. */
unsigned int package_flags(unsigned int kind, const FVM_Value &uri)
{
    if (!fvm_value_string_size(&uri) && (kind == FVM_ABC_NAMESPACE || kind == FVM_ABC_PACKAGE_NS))
    {
        return PublicPackage;
    }
    if ((kind == FVM_ABC_NAMESPACE || kind == FVM_ABC_PACKAGE_NS) &&
        matches(uri, "http://adobe.com/AS3/2006/builtin", sizeof("http://adobe.com/AS3/2006/builtin") - 1))
    {
        return AS3Package;
    }
    if (kind == FVM_ABC_NAMESPACE &&
        (matches(uri, "flash.utils:IDataInput", sizeof("flash.utils:IDataInput") - 1) ||
         matches(uri, "flash.utils:IDataOutput", sizeof("flash.utils:IDataOutput") - 1)))
    {
        return ByteArrayInterface;
    }
    if (kind == FVM_ABC_NAMESPACE &&
        matches(uri, "flash.events:IEventDispatcher", sizeof("flash.events:IEventDispatcher") - 1))
    {
        return DispatcherInterface;
    }
    if (kind == FVM_ABC_PACKAGE_NS)
    {
        if (matches(uri, "__AS3__.vec", sizeof("__AS3__.vec") - 1))
        {
            return VectorPackage;
        }
        if (matches(uri, "adobe.utils", sizeof("adobe.utils") - 1))
        {
            return AdobeUtilsPackage;
        }
        if (matches(uri, "flashvm", sizeof("flashvm") - 1))
        {
            return ExtensionPackage;
        }
        if (matches(uri, "flash.display", sizeof("flash.display") - 1))
        {
            return DisplayPackage;
        }
        if (matches(uri, "flash.display3D", sizeof("flash.display3D") - 1))
        {
            return Display3DPackage;
        }
        if (matches(uri, "flash.display3D.textures", sizeof("flash.display3D.textures") - 1))
        {
            return TexturesPackage;
        }
        if (matches(uri, "flash.events", sizeof("flash.events") - 1))
        {
            return EventsPackage;
        }
        if (matches(uri, "flash.errors", sizeof("flash.errors") - 1))
        {
            return ErrorsPackage;
        }
        if (matches(uri, "flash.net", sizeof("flash.net") - 1))
        {
            return NetPackage;
        }
        if (matches(uri, "flash.utils", sizeof("flash.utils") - 1))
        {
            return UtilsPackage;
        }
        if (matches(uri, "flash.geom", sizeof("flash.geom") - 1))
        {
            return GeomPackage;
        }
        if (matches(uri, "flash.text", sizeof("flash.text") - 1))
        {
            return TextPackage;
        }
        if (matches(uri, "flash.text.engine", sizeof("flash.text.engine") - 1))
        {
            return TextEnginePackage;
        }
        if (matches(uri, "flash.filters", sizeof("flash.filters") - 1))
        {
            return FiltersPackage;
        }
        if (matches(uri, "flash.permissions", sizeof("flash.permissions") - 1))
        {
            return PermissionsPackage;
        }
        if (matches(uri, "flash.concurrent", sizeof("flash.concurrent") - 1))
        {
            return ConcurrentPackage;
        }
        if (matches(uri, "flash.system", sizeof("flash.system") - 1))
        {
            return SystemPackage;
        }
        if (matches(uri, "flash.ui", sizeof("flash.ui") - 1))
        {
            return UiPackage;
        }
        if (matches(uri, "flash.xml", sizeof("flash.xml") - 1))
        {
            return XmlPackage;
        }
        if (matches(uri, "flash.accessibility", sizeof("flash.accessibility") - 1))
        {
            return AccessibilityPackage;
        }
        if (matches(uri, "flash.media", sizeof("flash.media") - 1))
        {
            return MediaPackage;
        }
        if (matches(uri, "flash.printing", sizeof("flash.printing") - 1))
        {
            return PrintingPackage;
        }
        if (matches(uri, "flash.profiler", sizeof("flash.profiler") - 1))
        {
            return ProfilerPackage;
        }
        if (matches(uri, "flash.debugger", sizeof("flash.debugger") - 1))
        {
            return DebuggerPackage;
        }
        if (matches(uri, "flash.trace", sizeof("flash.trace") - 1))
        {
            return TracePackage;
        }
        if (matches(uri, "flash.external", sizeof("flash.external") - 1))
        {
            return ExternalPackage;
        }
        if (matches(uri, "flash.sampler", sizeof("flash.sampler") - 1))
        {
            return SamplerPackage;
        }
    }
    return 0;
}


/* EN: Determine the host and type spellings for a static local name.
 * RU: Распознать поддерживаемые имена типов и нативных функций. */
void builtins(const FVM_Value &text, unsigned int packages, Name &out)
{
    /* EN: ASC can resolve the factory through a namespace set before applytype.
     * Static TypeName binding separately requires a qualified base in vector_types.cpp.
     * RU: ASC может найти фабрику в наборе пространств имён перед applytype.
     * Для статического TypeName в vector_types.cpp отдельно проверяется квалифицированная база. */
    if ((packages & VectorPackage) && !out.xml_attribute && !out.xml_any_namespace &&
        matches(text, "Vector", sizeof("Vector") - 1))
    {
        out.native = NativeVector;
        return;
    }
    if (packages & (PublicPackage | ErrorsPackage))
    {
        GlobalNative error = out.public_member ? error_class(text, false) : NoNative;
        if (error == NoNative && (packages & ErrorsPackage))
        {
            error = error_class(text, true);
        }
        if (error != NoNative)
        {
            out.type = error_type(error);
            out.native = error;
            out.builtin_type = true;
            return;
        }
    }
    if (out.public_member)
    {
        struct TypeName
        {
            const char *name; /* Empty-public spelling. */
            Type type;       /* Matching scalar type. */
            GlobalNative id; /* Global token when exposed at runtime. */
        };
        const TypeName types[] = {
            {"void", VoidType, NoNative}, {"Boolean", BooleanType, NativeBoolean},
            {"Number", NumberType, NativeNumber}, {"int", IntType, NativeInt},
            {"uint", UIntType, NativeUInt}, {"String", StringType, NativeString},
            {"Object", ObjectType, NativeObject}, {"Function", FunctionType, NativeFunction},
            {"Class", ClassType, NativeClass},
            {"Array", ArrayType, NativeArray}, {"RegExp", RegExpType, NativeRegExp}, {"Date", DateType, NativeDate},
            {"XML", XmlType, NativeXml}, {"XMLList", XmlListType, NativeXmlList}
        };
        for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); ++i)
        {
            if (matches(text, types[i].name, std::strlen(types[i].name)))
            {
                out.type = types[i].type;
                out.native = types[i].id;
                out.builtin_type = true;
                break;
            }
        }
        if (matches(text, "trace", 5))
        {
            out.native = NativeTrace;
        }
        else if (matches(text, "undefined", sizeof("undefined") - 1))
        {
            out.native = NativeUndefined;
        }
        else if (matches(text, "NaN", sizeof("NaN") - 1))
        {
            out.native = NativeNaN;
        }
        else if (matches(text, "Infinity", sizeof("Infinity") - 1))
        {
            out.native = NativeInfinity;
        }
        else if (matches(text, "Math", sizeof("Math") - 1))
        {
            out.native = NativeMath;
        }
        else if (out.native == NoNative)
        {
            out.native = number_utility(text);
        }
    }
    struct ClassName
    {
        unsigned int package; /* Approved namespace mask. */
        const char *text;     /* Exact counted class spelling. */
        GlobalNative native;  /* Runtime class identity. */
        Type type;           /* Reference coercion, or AnyType for an unimplemented type. */
    };
    const ClassName classes[] = {
        {FiltersPackage, "BitmapFilterQuality", NativeBitmapFilterQuality, AnyType},
        {FiltersPackage, "BitmapFilterType", NativeBitmapFilterType, AnyType},
        {FiltersPackage, "DisplacementMapFilterMode", NativeDisplacementMapFilterMode, AnyType},
        {FiltersPackage, "BitmapFilter", NativeBitmapFilter, BitmapFilterType},
        {FiltersPackage, "BlurFilter", NativeBlurFilter, BlurFilterType},
        {FiltersPackage, "ColorMatrixFilter", NativeColorMatrixFilter, ColorMatrixFilterType},
        {FiltersPackage, "DropShadowFilter", NativeDropShadowFilter, DropShadowFilterType},
        {FiltersPackage, "GlowFilter", NativeGlowFilter, GlowFilterType},
        {FiltersPackage, "BevelFilter", NativeBevelFilter, BevelFilterType},
        {FiltersPackage, "GradientGlowFilter", NativeGradientGlowFilter, GradientGlowFilterType},
        {FiltersPackage, "GradientBevelFilter", NativeGradientBevelFilter, GradientBevelFilterType},
        {FiltersPackage, "ConvolutionFilter", NativeConvolutionFilter, ConvolutionFilterType},
        {FiltersPackage, "DisplacementMapFilter", NativeDisplacementMapFilter, DisplacementMapFilterType},
        {UtilsPackage, "ByteArray", NativeByteArray, ByteArrayType},
        {UtilsPackage, "Timer", NativeTimer, TimerType},
        {UtilsPackage, "Endian", NativeEndian, AnyType},
        {UtilsPackage, "IDataInput", NativeDataInput, DataInputType},
        {UtilsPackage, "IDataOutput", NativeDataOutput, DataOutputType},
        {EventsPackage, "EventDispatcher", NativeEventDispatcher, EventDispatcherType},
        {EventsPackage, "EventPhase", NativeEventPhase, AnyType},
        {DisplayPackage, "DisplayObject", NativeDisplayObject, DisplayObjectType},
        {DisplayPackage, "InteractiveObject", NativeInteractiveObject, InteractiveObjectType},
        {DisplayPackage, "DisplayObjectContainer", NativeDisplayContainer, DisplayContainerType},
        {DisplayPackage, "Shape", NativeShape, ShapeType},
        {TextEnginePackage, "TextLine", NativeTextLine, TextLineType},
        {DisplayPackage, "Graphics", NativeGraphics, GraphicsType},
        {DisplayPackage, "GradientType", NativeGradientType, GradientTypeType},
        {DisplayPackage, "SpreadMethod", NativeSpreadMethod, SpreadMethodType},
        {DisplayPackage, "InterpolationMethod", NativeInterpolationMethod, InterpolationMethodType},
        {GeomPackage, "Matrix", NativeMatrix, MatrixType},
        {GeomPackage, "Utils3D", NativeUtils3D, AnyType},
        {GeomPackage, "Vector3D", NativeVector3D, Vector3DType},
        {GeomPackage, "PerspectiveProjection", NativeProjection, ProjectionType},
        {GeomPackage, "Matrix3D", NativeMatrix3D, Matrix3DType},
        {GeomPackage, "ColorTransform", NativeColorTransform, ColorTransformType},
        {GeomPackage, "Transform", NativeTransform, TransformType},
        {GeomPackage, "Point", NativePoint, PointType},
        {GeomPackage, "Rectangle", NativeRectangle, RectangleType},
        {TextPackage, "TextField", NativeTextField, TextFieldType},
        {TextPackage, "TextFormat", NativeTextFormat, TextFormatType},
        {TextPackage, "TextFieldAutoSize", NativeTextFieldAutoSize, AnyType},
        {TextPackage, "TextFieldType", NativeTextFieldType, AnyType},
        {TextPackage, "TextFormatAlign", NativeTextFormatAlign, AnyType},
        {TextPackage, "FontStyle", NativeFontStyle, AnyType},
        {TextPackage, "FontType", NativeFontType, AnyType},
        {TextPackage, "Font", NativeFont, FontType},
        {DisplayPackage, "BitmapData", NativeBitmapData, BitmapDataType},
        {DisplayPackage, "Bitmap", NativeBitmap, BitmapType},
        {DisplayPackage, "PixelSnapping", NativePixelSnapping, PixelSnappingType},
        {DisplayPackage, "IBitmapDrawable", NativeBitmapDrawable, BitmapDrawableType},
        {DisplayPackage, "Sprite", NativeSprite, SpriteType},
        {DisplayPackage, "MovieClip", NativeMovieClip, MovieClipType},
        {DisplayPackage, "SimpleButton", NativeSimpleButton, SimpleButtonType},
        {DisplayPackage, "Scene", NativeScene, SceneType},
        {DisplayPackage, "FrameLabel", NativeFrameLabel, FrameLabelType},
        {DisplayPackage, "Stage", NativeStage, StageType},
        {DisplayPackage, "Loader", NativeLoader, LoaderType},
        {DisplayPackage, "LoaderInfo", NativeLoaderInfo, LoaderInfoType},
        {NetPackage, "URLRequest", NativeURLRequest, URLRequestType},
        {NetPackage, "ObjectEncoding", NativeObjectEncoding, ObjectEncodingType},
        {EventsPackage, "Event", NativeEvent, EventType},
        {EventsPackage, "TextEvent", NativeTextEvent, TextEventType},
        {EventsPackage, "ErrorEvent", NativeErrorEvent, ErrorEventType},
        {EventsPackage, "SecurityErrorEvent", NativeSecurityErrorEvent, SecurityErrorEventType},
        {EventsPackage, "DataEvent", NativeDataEvent, DataEventType},
        {EventsPackage, "ActivityEvent", NativeActivityEvent, ActivityEventType},
        {EventsPackage, "FullScreenEvent", NativeFullScreenEvent, FullScreenEventType},
        {EventsPackage, "HTTPStatusEvent", NativeHTTPStatusEvent, HTTPStatusEventType},
        {EventsPackage, "StatusEvent", NativeStatusEvent, StatusEventType},
        {EventsPackage, "AsyncErrorEvent", NativeAsyncErrorEvent, AsyncErrorEventType},
        {EventsPackage, "ContextMenuEvent", NativeContextMenuEvent, ContextMenuEventType},
        {EventsPackage, "IMEEvent", NativeIMEEvent, IMEEventType},
        {EventsPackage, "NetFilterEvent", NativeNetFilterEvent, NetFilterEventType},
        {EventsPackage, "NetStatusEvent", NativeNetStatusEvent, NetStatusEventType},
        {EventsPackage, "SyncEvent", NativeSyncEvent, SyncEventType},
        {AccessibilityPackage, "AccessibilityProperties", NativeAccessibilityProperties, AccessibilityPropertiesType},
        {MediaPackage, "ID3Info", NativeID3Info, ID3InfoType},
        {MediaPackage, "SoundLoaderContext", NativeSoundLoaderContext, SoundLoaderContextType},
        {MediaPackage, "SoundTransform", NativeSoundTransform, SoundTransformType},
        {NetPackage, "URLRequestHeader", NativeURLRequestHeader, URLRequestHeaderType},
        {NetPackage, "FileFilter", NativeFileFilter, FileFilterType},
        {PrintingPackage, "PrintJobOptions", NativePrintJobOptions, PrintJobOptionsType},
        {TextPackage, "TextLineMetrics", NativeTextLineMetrics, TextLineMetricsType},
        {TextPackage, "CSMSettings", NativeCSMSettings, CSMSettingsType},
        {TextPackage, "TextExtent", NativeTextExtent, TextExtentType},
        {TextPackage, "TextRun", NativeTextRun, TextRunType},
        {UiPackage, "ContextMenuBuiltInItems", NativeContextMenuBuiltInItems, ContextMenuBuiltInItemsType},
        {UiPackage, "ContextMenuItem", NativeContextMenuItem, ContextMenuItemType},
        {NetPackage, "URLVariables", NativeURLVariables, URLVariablesType},
        {EventsPackage, "IEventDispatcher", NativeIEventDispatcher, EventDispatcherInterfaceType},
        {XmlPackage, "XMLTag", NativeXMLTag, XMLTagType},
        {EventsPackage, "IOErrorEvent", NativeIOErrorEvent, IOErrorEventType},
        {EventsPackage, "ProgressEvent", NativeProgressEvent, ProgressEventType},
        {EventsPackage, "OutputProgressEvent", NativeOutputProgressEvent, OutputProgressEventType},
        {EventsPackage, "SampleDataEvent", NativeSampleDataEvent, SampleDataEventType},
        {EventsPackage, "ShaderEvent", NativeShaderEvent, ShaderEventType},
        {EventsPackage, "StageVideoAvailabilityEvent", NativeStageVideoAvailabilityEvent, StageVideoAvailabilityEventType},
        {EventsPackage, "StageVideoEvent", NativeStageVideoEvent, StageVideoEventType},
        {EventsPackage, "AudioOutputChangeEvent", NativeAudioOutputChangeEvent, AudioOutputChangeEventType},
        {EventsPackage, "PermissionEvent", NativePermissionEvent, PermissionEventType},
        {EventsPackage, "GameInputEvent", NativeGameInputEvent, GameInputEventType},
        {EventsPackage, "MouseEvent", NativeMouseEvent, MouseEventType},
        {EventsPackage, "TouchEvent", NativeTouchEvent, TouchEventType},
        {EventsPackage, "GestureEvent", NativeGestureEvent, GestureEventType},
        {EventsPackage, "GesturePhase", NativeGesturePhase, AnyType},
        {EventsPackage, "TransformGestureEvent", NativeTransformGestureEvent, TransformGestureEventType},
        {EventsPackage, "PressAndTapGestureEvent", NativePressAndTapGestureEvent, PressAndTapGestureEventType},
        {EventsPackage, "KeyboardEvent", NativeKeyboardEvent, KeyboardEventType},
        {EventsPackage, "FocusEvent", NativeFocusEvent, FocusEventType},
        {EventsPackage, "TimerEvent", NativeTimerEvent, TimerEventType}
    };
    for (size_t i = 0; i < sizeof(classes) / sizeof(classes[0]); ++i)
    {
        const ClassName &klass = classes[i];
        if ((packages & klass.package) && matches(text, klass.text, std::strlen(klass.text)))
        {
            out.native = klass.native;
            out.type = klass.type;
            out.builtin_type = klass.type != AnyType;
            return;
        }
    }
    const GlobalNative option = option_class_id(text, packages);
    if (option != NoNative)
    {
        out.native = option;
        out.type = option_reference_type(option);
        out.builtin_type = out.type != AnyType;
        return;
    }
    if (library_name(text, packages, out))
    {
        return;
    }
    const GlobalNative uri = uri_utility(text, packages);
    if (uri != NoNative)
    {
        out.native = uri;
        return;
    }
    if (packages & UtilsPackage)
    {
        const GlobalNative utility = timer_utility(text);
        if (utility != NoNative)
        {
            out.native = utility;
            return;
        }
        const GlobalNative reflect = reflection_utility(text);
        if (reflect != NoNative)
        {
            out.native = reflect;
            return;
        }
    }
    if (!(packages & ExtensionPackage))
    {
        return;
    }
    if (matches(text, "Channel", 7))
    {
        out.native = NativeChannel;
        out.type = ChannelType;
    }
    else if (matches(text, "Mutex", 5))
    {
        out.native = NativeMutex;
        out.type = MutexType;
    }
    else if (matches(text, "Table", 5))
    {
        out.native = NativeTable;
        out.type = TableType;
    }
    else if (matches(text, "Async", 5))
    {
        out.native = NativeAsync;
    }
    else if (matches(text, FVM_NATIVE_EXTENSION_NAMESPACE_NAME, FVM_NATIVE_EXTENSION_NAMESPACE_LENGTH))
    {
        out.native = NativeExtensions;
    }
    else if (matches(text, "StyxTerminal", 12))
    {
        out.native = NativeStyxTerminal;
    }
    else if (matches(text, "Task", 4))
    {
        out.type = TaskType;
    }
    else if (matches(text, "TaskResult", 10))
    {
        out.type = TaskResultType;
    }
    else if (matches(text, "Ref", 3))
    {
        out.native = NativeRef;
        out.type = RefType;
    }
    out.builtin_type = out.type != AnyType;
}
}
