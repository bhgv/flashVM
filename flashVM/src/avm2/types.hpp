/* Copyright (c) 2026 bhgv
 * EN: AVM2 signature defaults and conversions over the existing FlashVM values.
 * RU: Типы, значения по умолчанию и преобразования AVM2 поверх значений FlashVM.
 */
#ifndef FVM_AVM2_TYPES_HPP
#define FVM_AVM2_TYPES_HPP
#include "flashvm/value.h"

struct FVM_AVM2Movie; /* Movie-local class and interface identities. */

namespace fvm_avm2
{
enum Type
{
    AnyType,     /* Wildcard. */
    VoidType,    /* Method without a value. */
    BooleanType, /* Boolean primitive. */
    NumberType,  /* IEEE number, including NaN. */
    IntType,     /* Signed 32-bit value stored as an exact Number. */
    UIntType,    /* Unsigned 32-bit value stored as an exact Number. */
    StringType,  /* String or null under implicit coercion. */
    ObjectType,  /* Object and scalar values, with undefined coerced to null. */
    ArrayType,   /* Native Array or null. */
    DateType,    /* Native timestamp or null. */
    RegExpType,  /* Compiled RegExp or null. */
    ByteArrayType, /* Local binary buffer or null. */
    DataInputType, /* Builtin IDataInput reference or null. */
    DataOutputType, /* Builtin IDataOutput reference or null. */
    ChannelType, /* Managed flashvm.Channel or null. */
    MutexType,   /* Managed flashvm.Mutex or null. */
    TableType,   /* Managed flashvm.Table or null. */
    TaskType,    /* Managed flashvm.Task or null. */
    TaskResultType, /* Managed flashvm.TaskResult or null. */
    ErrorType,   /* AS3 Error, including a materialized host fault. */
    ArgumentErrorType, /* AS3 ArgumentError or null. */
    EvalErrorType, /* AS3 EvalError or null. */
    RangeErrorType, /* AS3 RangeError or null. */
    ReferenceErrorType, /* AS3 ReferenceError or null. */
    SecurityErrorType, /* AS3 SecurityError or null. */
    SyntaxErrorType, /* AS3 SyntaxError or null. */
    TypeErrorType, /* AS3 TypeError or null. */
    URIErrorType, /* AS3 URIError or null. */
    VerifyErrorType, /* AS3 VerifyError or null. */
    IOErrorType, /* AS3 IOError or null. */
    EOFErrorType, /* AS3 EOFError or null. */
    IllegalOperationErrorType, /* AS3 IllegalOperationError or null. */
    DefinitionErrorType, /* AS3 DefinitionError or null. */
    UninitializedErrorType, /* AS3 UninitializedError or null. */
    InvalidSWFErrorType, /* AS3 InvalidSWFError or null. */
    MemoryErrorType, /* AS3 MemoryError or null. */
    ScriptTimeoutErrorType, /* AS3 ScriptTimeoutError or null. */
    StackOverflowErrorType, /* AS3 StackOverflowError or null. */
    RefType,     /* Managed flashvm.Ref or null. */
    FunctionType,      /* AVM2 function, bound method or null. */
    DisplayObjectType, /* Native clip or null. */
    DisplayContainerType, /* Native display container or null. */
    ShapeType,         /* Script-created vector shape. */
    SpriteType,        /* Native Sprite or MovieClip. */
    MovieClipType,     /* Native timeline clip. */
    GraphicsType,      /* Pen and retainable owner binding. */
    MatrixType,        /* Native affine Matrix or null. */
    LoaderType,        /* Native Loader container or null. */
    LoaderInfoType,    /* LoaderInfo state or null. */
    URLRequestType,    /* Native URLRequest or null. */
    EventType,         /* Native event including its subclasses, or null. */
    IOErrorEventType,  /* Native loader I/O error event or null. */
    ProgressEventType, /* Native loader progress event or null. */
    ClassInstanceType, /* Authored class reference identified in the movie domain. */
    SceneType,         /* Readonly native scene descriptor or null. */
    FrameLabelType,    /* Readonly native frame label or null. */
    StageType,         /* Host-owned stage or null. */
    EventDispatcherType, /* A dispatcher, display object or LoaderInfo. */
    InteractiveObjectType, /* A display object with pointer and focus handling, or null. */
    MouseEventType,     /* Native mouse event or null. */
    KeyboardEventType,  /* Native keyboard event or null. */
    TimerType,          /* Owner-local Timer or null. */
    TimerEventType,     /* Native TimerEvent or null. */
    BitmapDataType,    /* Native writable bitmap data or null. */
    BitmapType,        /* Native Bitmap display object or null. */
    BitmapDrawableType, /* BitmapData or a native DisplayObject implementing IBitmapDrawable. */
    PointType,         /* Native Point or null. */
    RectangleType,     /* Native Rectangle or null. */
    TextFieldType,     /* Native text display leaf or null. */
    TextFormatType,    /* Native text layout format or null. */
    FocusEventType,    /* Native FocusEvent or null. */
    XmlType,           /* Managed E4X XML or null. */
    XmlListType,       /* Managed E4X XMLList or null. */
    BitmapFilterType,  /* Native filter base or null. */
    BlurFilterType,    /* Native BlurFilter or null. */
    ColorMatrixFilterType, /* Native ColorMatrixFilter or null. */
    DropShadowFilterType, /* Native DropShadowFilter or null. */
    GlowFilterType, /* Native GlowFilter or null. */
    BevelFilterType, /* Native BevelFilter or null. */
    GradientGlowFilterType, /* Native GradientGlowFilter or null. */
    GradientBevelFilterType, /* Native GradientBevelFilter or null. */
    ConvolutionFilterType, /* Native ConvolutionFilter or null. */
    DisplacementMapFilterType, /* Native DisplacementMapFilter or null. */
    ColorTransformType,    /* Native eight-channel ColorTransform or null. */
    TransformType,         /* Transform bound to a native display node, or null. */
    ClassType,             /* A verified class object or null. */
    SimpleButtonType,      /* Authored native button or null. */
    FontType,              /* Native embedded-font view or null. */
    TextEventType, /* Native TextEvent or null. */
    ErrorEventType, /* Native ErrorEvent or null. */
    SecurityErrorEventType, /* Native SecurityErrorEvent or null. */
    DataEventType, /* Native DataEvent or null. */
    ActivityEventType, /* Native ActivityEvent or null. */
    FullScreenEventType, /* Native FullScreenEvent or null. */
    HTTPStatusEventType, /* Native HTTPStatusEvent or null. */
    StatusEventType, /* Native StatusEvent or null. */
    AsyncErrorEventType, /* Native AsyncErrorEvent or null. */
    ContextMenuEventType, /* Native ContextMenuEvent or null. */
    IMEEventType, /* Native IMEEvent or null. */
    NetFilterEventType, /* Native NetFilterEvent or null. */
    NetStatusEventType, /* Native NetStatusEvent or null. */
    SyncEventType, /* Native SyncEvent or null. */
    AccessibilityPropertiesType, /* Native AccessibilityProperties or null. */
    ID3InfoType, /* Native ID3Info or null. */
    SoundLoaderContextType, /* Native SoundLoaderContext or null. */
    SoundTransformType, /* Native SoundTransform or null. */
    URLRequestHeaderType, /* Native URLRequestHeader or null. */
    FileFilterType, /* Native FileFilter or null. */
    PrintJobOptionsType, /* Native PrintJobOptions or null. */
    TextLineMetricsType, /* Native TextLineMetrics or null. */
    CSMSettingsType, /* Native CSMSettings or null. */
    TextExtentType, /* Native TextExtent or null. */
    TextRunType, /* Native TextRun or null. */
    ContextMenuBuiltInItemsType, /* Native ContextMenuBuiltInItems or null. */
    XMLTagType, /* Native XMLTag or null. */
    ContextMenuItemType, /* Native ContextMenuItem or null. */
    URLVariablesType, /* Native URLVariables or null. */
    EventDispatcherInterfaceType, /* Native IEventDispatcher reference or null. */
    NamespaceValueType, /* Native Namespace reference or null. */
    QNameValueType, /* Native QName reference or null. */
    StackFrameType, /* Native StackFrame reference or null. */
    SampleType, /* Native Sample reference or null. */
    NewObjectSampleType, /* Native NewObjectSample reference or null. */
    DeleteObjectSampleType, /* Native DeleteObjectSample reference or null. */
    ContextMenuType, /* Native ContextMenu reference or null. */
    ApplicationDomainType, /* Native ApplicationDomain reference or null. */
    SecurityDomainType, /* Native SecurityDomain reference or null. */
    LoaderContextType /* Native LoaderContext reference or null. */,
    XmlNodeType /* Native XMLNode reference or null. */,
    XmlDocumentType /* Native XMLDocument reference or null. */,
    XmlParserType /* Native XMLParser reference or null. */,
    FileReferenceType /* Native FileReference reference or null. */,
    FileReferenceListType /* Native FileReferenceList reference or null. */,
    NetConnectionType /* Native NetConnection reference or null. */,
    NetStreamType /* Native NetStream reference or null. */,
    XmlSocketType /* Native XMLSocket reference or null. */,
    LocalConnectionType /* Native LocalConnection reference or null. */,
    SharedObjectType /* Native SharedObject reference or null. */,
    CameraType /* Native Camera reference or null. */,
    MicrophoneType /* Native Microphone reference or null. */,
    URLLoaderType /* Native URLLoader reference or null. */,
    URLStreamType /* Native URLStream reference or null. */,
    ResponderType /* Native Responder reference or null. */,
    DictionaryType /* Native Dictionary reference or null. */,
    StyleSheetType /* Native StyleSheet reference or null. */,
    MorphShapeType /* Native MorphShape reference or null. */,
    AVM1MovieType /* Native AVM1Movie reference or null. */,
    AccessibilityImplementationType /* Native AccessibilityImplementation reference or null. */,
    SetIntervalTimerType /* Native SetIntervalTimer reference or null. */,
    SoundType /* Native Sound reference or null. */,
    SoundChannelType /* Native SoundChannel reference or null. */,
    VideoType /* Native Video reference or null. */,
    StaticTextType /* Native StaticText reference or null. */,
    TextSnapshotType /* Native TextSnapshot reference or null. */,
    DynamicPropertyOutputType /* Native DynamicPropertyOutput reference or null. */,
    IDynamicPropertyOutputType /* Native IDynamicPropertyOutput reference or null. */,
    IDynamicPropertyWriterType /* Native IDynamicPropertyWriter reference or null. */,
    IExternalizableType /* Native IExternalizable reference or null. */,
    ObjectInputType /* Native ObjectInput reference or null. */,
    ObjectOutputType, /* Native ObjectOutput reference or null. */
    ProxyType, /* Native Proxy reference or null. */
    SocketType, /* Native Socket reference or null. */
    WeakFunctionClosureType, /* Internal weak function listener reference or null. */
    WeakMethodClosureType, /* Internal weak receiver listener reference or null. */
    PrintJobType, /* Native PrintJob reference or null. */
    ProductManagerType, /* Native ProductManager reference or null. */
    ApplicationClassType /* Class type named by a Property index in an application domain. */,
    ActionScriptVersionType /* Native ActionScriptVersion reference or null. */,
    BitmapDataChannelType /* Native BitmapDataChannel reference or null. */,
    BlendModeType /* Native BlendMode reference or null. */,
    CapsStyleType /* Native CapsStyle reference or null. */,
    JointStyleType /* Native JointStyle reference or null. */,
    LineScaleModeType /* Native LineScaleMode reference or null. */,
    StageAlignType /* Native StageAlign reference or null. */,
    StageDisplayStateType /* Native StageDisplayState reference or null. */,
    StageQualityType /* Native StageQuality reference or null. */,
    StageScaleModeType /* Native StageScaleMode reference or null. */,
    SWFVersionType /* Native SWFVersion reference or null. */,
    URLLoaderDataFormatType /* Native URLLoaderDataFormat reference or null. */,
    URLRequestMethodType /* Native URLRequestMethod reference or null. */,
    SharedObjectFlushStatusType /* Native SharedObjectFlushStatus reference or null. */,
    GradientTypeType /* Native GradientType reference or null. */,
    InterpolationMethodType /* Native InterpolationMethod reference or null. */,
    SpreadMethodType /* Native SpreadMethod reference or null. */,
    PixelSnappingType /* Native PixelSnapping reference or null. */,
    ObjectEncodingType, /* Native ObjectEncoding reference or null. */
    IMEType, /* Native input method event dispatcher or null. */
    VectorIntType, /* Dense Vector of signed 32-bit integers. */
    VectorUIntType, /* Dense Vector of unsigned 32-bit integers. */
    VectorNumberType, /* Dense Vector of binary64 numbers. */
    VectorAnyType, /* Dense Vector of arbitrary AS3 values. */
    VectorObjectType, /* Dense Vector of Object values. */
    VectorSpatialType, /* Dense Vector of Vector3D references or nulls. */
    Vector3DType, /* Native spatial vector or null. */
    ProjectionType, /* Native perspective camera or null. */
    Matrix3DType, /* Native homogeneous matrix or null. */
    VectorNestedIntType, /* Vector.<Vector.<int>> or null. */
    VectorNestedUIntType, /* Vector.<Vector.<uint>> or null. */
    VectorNestedNumberType, /* Vector.<Vector.<Number>> or null. */
    VectorNestedAnyType, /* Vector.<Vector.<*>> or null. */
    VectorNestedObjectType, /* Vector.<Vector.<Object>> or null. */
    VectorNestedSpatialType, /* Vector.<Vector.<flash.geom.Vector3D>> or null. */
    GraphicsPathType, /* Native GraphicsPath reference or null. */
    GraphicsTrianglePathType, /* Native GraphicsTrianglePath reference or null. */
    GraphicsSolidFillType, /* Native GraphicsSolidFill reference or null. */
    GraphicsEndFillType, /* Native GraphicsEndFill reference or null. */
    IGraphicsDataType, /* Native graphics-data marker interface or null. */
    IGraphicsPathType, /* Native graphics-path marker interface or null. */
    IGraphicsFillType, /* Native graphics-fill marker interface or null. */
    VectorGraphicsDataType, /* Vector.<IGraphicsData> or null. */
    VectorGraphicsPathType, /* Vector.<IGraphicsPath> or null. */
    VectorGraphicsFillType, /* Vector.<IGraphicsFill> or null. */
    GraphicsBitmapFillType, /* Native GraphicsBitmapFill reference or null. */
    GraphicsGradientFillType, /* Native GraphicsGradientFill reference or null. */
    GraphicsStrokeType, /* Native GraphicsStroke reference or null. */
    IGraphicsStrokeType, /* Native graphics-stroke marker interface or null. */
    VectorGraphicsStrokeType, /* Vector.<IGraphicsStroke> or null. */
    SampleDataEventType, /* Native SampleDataEvent reference or null. */
    FontDescriptionType, /* EN: Managed FTE font request. RU: Управляемый запрос шрифта FTE. */
    ElementFormatType, /* EN: Managed FTE element style. RU: Управляемый стиль элемента FTE. */
    ContentElementType, /* Base content reference / Ссылка на базовый тип. */
    TextElementType, /* Text leaf / Текстовый лист. */
    GraphicElementType, /* Graphic leaf / Графический лист. */
    VectorContentElementType, /* Vector.<ContentElement> or null / Вектор элементов или null. */
    FontMetricsType, /* FTE metrics snapshot / Снимок метрик FTE. */
    GroupElementType, /* Composite FTE content / Составное содержимое FTE. */
    TabStopType, TextJustifierType, SpaceJustifierType, EastAsianJustifierType, TextBlockType,
    VectorTabStopType, /* Vector.<TabStop> or null / Вектор табуляции или null. */
    TextLineType, /* Native text line display node / Нативный узел строки. */
    ShaderType, ShaderDataType, ShaderParameterType, ShaderInputType,
    ShaderParameterTypeType, ShaderPrecisionType, ShaderJobType, ShaderFilterType, /* Shader references / Ссылки Shader. */
    ShaderEventType, /* EN: ShaderEvent reference or null. / RU: Ссылка ShaderEvent или null. */
    GraphicsShaderFillType, /* EN: GraphicsShaderFill reference or null. / RU: Ссылка GraphicsShaderFill или null. */
    TouchEventType, /* EN: TouchEvent reference or null. RU: Ссылка TouchEvent или null. */
    GestureEventType, TransformGestureEventType, PressAndTapGestureEventType,
    VectorStringType, VectorNestedStringType, /* EN: String vectors. RU: Векторы строк. */
    VectorBitmapDataType, /* EN: BitmapData reference vector. RU: Вектор ссылок BitmapData. */
    MouseCursorDataType, /* EN: Cursor metadata and frame references. RU: Метаданные и ссылки кадров. */
    StageVideoAvailabilityEventType, /* EN: Managed availability event. RU: Управляемое событие доступности. */
    StageVideoEventType, /* EN: Managed render state event. RU: Управляемое событие состояния вывода. */
    StageVideoAvailabilityType, /* EN: Availability constants class. RU: Класс констант доступности. */
    StageVideoType, /* EN: Stage-owned plane or null. RU: Видеоплоскость Stage или null. */
    VectorStageVideoType, /* EN: Vector.<StageVideo> or null. RU: Вектор плоскостей или null. */
    MicrophoneEnhancedOptionsType, /* EN: Copied enhanced settings. RU: Копия настроек. */
    OutputProgressEventType, /* EN: Number-valued progress fields. RU: Числовые поля прогресса. */
    Stage3DType, /* EN: Managed Stage3D handle. RU: Управляемый Stage3D. */
    Context3DType, /* EN: Managed graphics context. RU: Управляемый графический контекст. */
    VectorStage3DType, /* EN: Vector.<Stage3D>. RU: Вектор Stage3D. */
    VertexBuffer3DType, /* EN: Vertex buffer reference. RU: Ссылка на буфер вершин. */
    IndexBuffer3DType, /* EN: Index buffer reference. RU: Ссылка на буфер индексов. */
    TextureBaseType, /* EN: Base texture reference. RU: Ссылка на базовую текстуру. */
    TextureType, /* EN: 2D texture reference. RU: Ссылка на двумерную текстуру. */
    CubeTextureType, /* EN: Cube texture reference. RU: Ссылка на кубическую текстуру. */
    Program3DType, /* EN: Program reference. RU: Ссылка на программу. */
    StandardWorkerType, /* Worker facade / Представление Worker. */
    StandardWorkerDomainType, /* WorkerDomain facade / Представление домена. */
    VectorStandardWorkerType, /* Vector.<Worker> / Вектор Worker. */
    StandardMessageChannelType, /* MessageChannel / Канал сообщений. */
    StandardMutexType, /* Mutex / Мьютекс. */
    StandardConditionType, /* Condition / Условие. */
    RectangleTextureType, /* Rectangle texture / Прямоугольная текстура. */
    GameInputType, /* Controller entry object / Объект входа контроллеров. */
    GameInputDeviceType, /* Controller device / Устройство. */
    GameInputControlType, /* Controller control / Контрол. */
    GameInputEventType, /* Controller device event / Событие контроллера. */
    AudioDeviceManagerType,
    AudioOutputChangeReasonType,
    AudioOutputChangeEventType, /* FP27 audio output / Аудиовыход FP27. */
    PermissionStatusType, /* AIR permission status / Состояние разрешения AIR. */
    PermissionEventType, /* AIR permission event / Событие разрешений AIR. */
    ExtensionContextType, /* AIR native extension / Нативное расширение AIR. */
    ExtensionInfoType /* AIR 50 extension metadata / Данные расширения AIR 50. */
};


/* EN: Recognize the contiguous family of native error reference types.
 * RU: Распознать диапазон нативных типов ошибок. */
inline bool is_error_type(Type type)
{
    return type >= ErrorType && type <= StackOverflowErrorType;
}


/* EN: Identify appended payload event reference types.
 * RU: Распознать добавленные ссылочные типы событий с данными. */
inline bool appended_payload_event_type(Type type)
{
    return type == StageVideoAvailabilityEventType || type == StageVideoEventType ||
        type == OutputProgressEventType || type == GameInputEventType || type == AudioOutputChangeEventType ||
        type == PermissionEventType;
}


/* EN: Set the implicit initial value of type in out.
 * RU: Записать в out неявное начальное значение типа type. */
void default_value(Type type, FVM_Value &out);


/* EN: Test the existing value type without coercion.
 * RU: Проверить текущий тип значения без преобразования. */
bool matches_type(const FVM_AVM2Movie &movie, const FVM_Value &value, Type type, size_t klass);


/* [GC:] EN: Convert a rooted operand in place. AS3 String coercion preserves
 * null, while convert_string requests its spelled representation.
 * RU: Преобразовать укоренённый операнд. Неявный String сохраняет null,
 * а convert_string запрашивает его строковое представление. */
FVM_Result coerce(FVM_Context *context, FVM_Value &value, Type type, bool convert_string = false);

}
#endif
