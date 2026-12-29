/* Copyright (c) 2026 bhgv
 * EN: Counted ABC names, with distinct identities for private namespaces.
 * RU: Имена ABC с учётом длины и отдельными идентификаторами закрытых пространств.
 */
#ifndef FVM_AVM2_NAMES_HPP
#define FVM_AVM2_NAMES_HPP
#include "types.hpp"
#include "../details/vector.hpp"

struct FVM_ABCLayout; /* Structural locations in a single ABC. */

namespace fvm_avm2
{
enum GlobalNative
{
    NoNative,      /* No approved global binding. */
    NativeTrace,   /* Public trace routed to the existing host sink. */
    NativeChannel, /* flashvm.Channel class. */
    NativeMutex,   /* flashvm.Mutex class. */
    NativeTable,               /* flashvm.Table class. */
    NativeAsync,               /* flashvm.Async namespace. */
    NativeStyxTerminal,        /* Host-installed flashvm.StyxTerminal object. */
    NativeObject,              /* Object base class of the display hierarchy. */
    NativeEventDispatcher,     /* flash.events.EventDispatcher. */
    NativeDisplayObject,       /* flash.display.DisplayObject. */
    NativeInteractiveObject,   /* flash.display.InteractiveObject. */
    NativeDisplayContainer,    /* flash.display.DisplayObjectContainer. */
    NativeSprite,              /* flash.display.Sprite. */
    NativeMovieClip,           /* flash.display.MovieClip. */
    NativeLoader,              /* flash.display.Loader. */
    NativeLoaderInfo,          /* flash.display.LoaderInfo. */
    NativeURLRequest,          /* flash.net.URLRequest. */
    NativeEvent,               /* flash.events.Event. */
    NativeIOErrorEvent,        /* flash.events.IOErrorEvent. */
    NativeProgressEvent,       /* flash.events.ProgressEvent. */
    NativeError,              /* Public AS3 Error class. */
    NativeArgumentError, /* AS3 ArgumentError class. */
    NativeEvalError, /* AS3 EvalError class. */
    NativeRangeError, /* AS3 RangeError class. */
    NativeReferenceError, /* AS3 ReferenceError class. */
    NativeSecurityError, /* AS3 SecurityError class. */
    NativeSyntaxError, /* AS3 SyntaxError class. */
    NativeTypeError, /* AS3 TypeError class. */
    NativeURIError, /* AS3 URIError class. */
    NativeVerifyError, /* AS3 VerifyError class. */
    NativeIOError, /* AS3 IOError class. */
    NativeEOFError, /* AS3 EOFError class. */
    NativeIllegalOperationError, /* AS3 IllegalOperationError class. */
    NativeDefinitionError, /* AS3 DefinitionError class. */
    NativeUninitializedError, /* AS3 UninitializedError class. */
    NativeInvalidSWFError, /* AS3 InvalidSWFError class. */
    NativeMemoryError, /* AS3 MemoryError class. */
    NativeScriptTimeoutError, /* AS3 ScriptTimeoutError class. */
    NativeStackOverflowError, /* AS3 StackOverflowError class. */
    NativeRef,                 /* flashvm.Ref for an explicit live cell reference. */
    NativeArray,               /* Global Array class and conversion. */
    NativeBoolean,             /* Global Boolean class and conversion. */
    NativeNumber,              /* Global Number class and conversion. */
    NativeInt,                 /* Global int class and conversion. */
    NativeUInt,                /* Global uint class and conversion. */
    NativeString,              /* Global String class and conversion. */
    NativeFunction,            /* Global Function type token. */
    NativeUndefined,           /* Global missing-value constant. */
    NativeNaN,                 /* Global quiet NaN constant. */
    NativeInfinity,            /* Global positive infinity constant. */
    NativeMath,                /* Global AS3 Math class token. */
    NativeRegExp,              /* Global AS3 RegExp class token. */
    NativeByteArray,           /* flash.utils.ByteArray. */
    NativeEndian,              /* flash.utils.Endian. */
    NativeDataInput,           /* flash.utils.IDataInput. */
    NativeDataOutput,          /* flash.utils.IDataOutput. */
    NativeObjectEncoding,      /* flash.net.ObjectEncoding. */
    NativeDate,                /* Global AS3 Date class. */
    NativeShape,               /* flash.display.Shape. */
    NativeGraphics,            /* flash.display.Graphics. */
    NativeMatrix,              /* flash.geom.Matrix. */
    NativeGradientType,        /* flash.display.GradientType constants. */
    NativeSpreadMethod,        /* flash.display.SpreadMethod constants. */
    NativeInterpolationMethod, /* flash.display.InterpolationMethod constants. */
    NativeScene,               /* flash.display.Scene. */
    NativeFrameLabel,          /* flash.display.FrameLabel. */
    NativeStage,              /* flash.display.Stage. */
    NativeMouseEvent,         /* flash.events.MouseEvent. */
    NativeKeyboardEvent,      /* flash.events.KeyboardEvent. */
    NativeTimer,              /* flash.utils.Timer. */
    NativeTimerEvent,         /* flash.events.TimerEvent. */
    NativeGetTimer,           /* flash.utils.getTimer. */
    NativeSetTimeout,         /* flash.utils.setTimeout. */
    NativeSetInterval,        /* flash.utils.setInterval. */
    NativeClearTimeout,       /* flash.utils.clearTimeout. */
    NativeClearInterval,      /* flash.utils.clearInterval. */
    NativeBitmapData,         /* flash.display.BitmapData. */
    NativeBitmap,             /* flash.display.Bitmap. */
    NativePixelSnapping,      /* flash.display.PixelSnapping. */
    NativeBitmapDrawable,     /* flash.display.IBitmapDrawable. */
    NativePoint,              /* flash.geom.Point. */
    NativeRectangle,          /* flash.geom.Rectangle. */
    NativeTextField,          /* flash.text.TextField. */
    NativeTextFormat,         /* flash.text.TextFormat. */
    NativeTextFieldAutoSize,  /* flash.text.TextFieldAutoSize constants. */
    NativeTextFieldType,      /* flash.text.TextFieldType constants. */
    NativeFocusEvent,         /* flash.events.FocusEvent. */
    NativeXml,                /* Global E4X XML class. */
    NativeXmlList,            /* Global E4X XMLList class. */
    NativeGetDefinitionByName,      /* flash.utils.getDefinitionByName. */
    NativeGetQualifiedClassName,   /* flash.utils.getQualifiedClassName. */
    NativeGetQualifiedSuperclassName, /* flash.utils.getQualifiedSuperclassName. */
    NativeParseInt,             /* Global parseInt. */
    NativeParseFloat,           /* Global parseFloat. */
    NativeIsNaN,                /* Global isNaN. */
    NativeIsFinite,             /* Global isFinite. */
    NativeBitmapFilter,         /* flash.filters.BitmapFilter. */
    NativeBlurFilter,           /* flash.filters.BlurFilter. */
    NativeColorMatrixFilter,    /* flash.filters.ColorMatrixFilter. */
    NativeDropShadowFilter, /* flash.filters.DropShadowFilter. */
    NativeGlowFilter, /* flash.filters.GlowFilter. */
    NativeBevelFilter, /* flash.filters.BevelFilter. */
    NativeGradientGlowFilter, /* flash.filters.GradientGlowFilter. */
    NativeGradientBevelFilter, /* flash.filters.GradientBevelFilter. */
    NativeConvolutionFilter, /* flash.filters.ConvolutionFilter. */
    NativeDisplacementMapFilter, /* flash.filters.DisplacementMapFilter. */
    NativeBitmapFilterQuality,   /* flash.filters.BitmapFilterQuality constants. */
    NativeBitmapFilterType,      /* flash.filters.BitmapFilterType constants. */
    NativeDisplacementMapFilterMode, /* flash.filters.DisplacementMapFilterMode constants. */
    NativeColorTransform,      /* flash.geom.ColorTransform. */
    NativeTransform,           /* flash.geom.Transform. */
    NativeTask,                /* Runtime identity of an Async worker task. */
    NativeTaskResult,          /* Runtime identity of a completed worker result. */
    NativeClass,               /* Global Class type token. */
    NativeSimpleButton,        /* flash.display.SimpleButton. */
    NativeTextFormatAlign,     /* flash.text.TextFormatAlign. */
    NativeFontStyle,           /* flash.text.FontStyle. */
    NativeFontType,            /* flash.text.FontType. */
    NativeEventPhase,          /* flash.events.EventPhase constants. */
    NativeFont,                /* flash.text.Font. */
    NativeActionScriptVersion,  /* flash.display.ActionScriptVersion. */
    NativeBitmapDataChannel,    /* flash.display.BitmapDataChannel. */
    NativeBlendMode,            /* flash.display.BlendMode. */
    NativeCapsStyle,            /* flash.display.CapsStyle. */
    NativeJointStyle,           /* flash.display.JointStyle. */
    NativeLineScaleMode,        /* flash.display.LineScaleMode. */
    NativeStageAlign,           /* flash.display.StageAlign. */
    NativeStageDisplayState,    /* flash.display.StageDisplayState. */
    NativeStageQuality,         /* flash.display.StageQuality. */
    NativeStageScaleMode,       /* flash.display.StageScaleMode. */
    NativeSWFVersion, /* flash.display.SWFVersion. */
    NativeURLLoaderDataFormat, /* flash.net.URLLoaderDataFormat. */
    NativeURLRequestMethod, /* flash.net.URLRequestMethod. */
    NativeSharedObjectFlushStatus, /* flash.net.SharedObjectFlushStatus. */
    NativeIMEConversionMode, /* flash.system.IMEConversionMode. */
    NativeSecurityPanel, /* flash.system.SecurityPanel. */
    NativeAntiAliasType, /* flash.text.AntiAliasType. */
    NativeGridFitType, /* flash.text.GridFitType. */
    NativeTextColorType, /* flash.text.TextColorType. */
    NativeTextDisplayMode, /* flash.text.TextDisplayMode. */
    NativeTextFormatDisplay, /* flash.text.TextFormatDisplay. */
    NativeKeyLocation, /* flash.ui.KeyLocation. */
    NativeXMLNodeType, /* flash.xml.XMLNodeType. */
    NativePrintJobOrientation, /* flash.printing.PrintJobOrientation. */
    NativeTextEvent, /* flash.events.TextEvent. */
    NativeErrorEvent, /* flash.events.ErrorEvent. */
    NativeSecurityErrorEvent, /* flash.events.SecurityErrorEvent. */
    NativeDataEvent, /* flash.events.DataEvent. */
    NativeActivityEvent, /* flash.events.ActivityEvent. */
    NativeFullScreenEvent, /* flash.events.FullScreenEvent. */
    NativeHTTPStatusEvent, /* flash.events.HTTPStatusEvent. */
    NativeStatusEvent, /* flash.events.StatusEvent. */
    NativeAsyncErrorEvent, /* flash.events.AsyncErrorEvent. */
    NativeContextMenuEvent, /* flash.events.ContextMenuEvent. */
    NativeIMEEvent, /* flash.events.IMEEvent. */
    NativeNetFilterEvent, /* flash.events.NetFilterEvent. */
    NativeNetStatusEvent, /* flash.events.NetStatusEvent. */
    NativeSyncEvent, /* flash.events.SyncEvent. */
    NativeAccessibilityProperties, /* flash.accessibility.AccessibilityProperties. */
    NativeID3Info, /* flash.media.ID3Info. */
    NativeSoundLoaderContext, /* flash.media.SoundLoaderContext. */
    NativeSoundTransform, /* flash.media.SoundTransform. */
    NativeURLRequestHeader, /* flash.net.URLRequestHeader. */
    NativeFileFilter, /* flash.net.FileFilter. */
    NativePrintJobOptions, /* flash.printing.PrintJobOptions. */
    NativeTextLineMetrics, /* flash.text.TextLineMetrics. */
    NativeCSMSettings, /* flash.text.CSMSettings. */
    NativeTextExtent, /* flash.text.TextExtent. */
    NativeTextRun, /* flash.text.TextRun. */
    NativeContextMenuBuiltInItems, /* flash.ui.ContextMenuBuiltInItems. */
    NativeXMLTag, /* flash.xml.XMLTag. */
    NativeContextMenuItem, /* flash.ui.ContextMenuItem. */
    NativeURLVariables, /* flash.net.URLVariables. */
    NativeIEventDispatcher, /* flash.events.IEventDispatcher. */
    NativeDecodeURI, /* AS3 decodeURI utility. */
    NativeDecodeURIComponent, /* AS3 decodeURIComponent utility. */
    NativeEncodeURI, /* AS3 encodeURI utility. */
    NativeEncodeURIComponent, /* AS3 encodeURIComponent utility. */
    NativeEscape, /* AS3 escape utility. */
    NativeUnescape, /* AS3 unescape utility. */
    NativeEscapeMultiByte, /* AS3 escapeMultiByte utility. */
    NativeUnescapeMultiByte, /* AS3 unescapeMultiByte utility. */
    NativeIsXMLName, /* AS3 isXMLName utility. */
    NativeNamespace, /* Namespace. */
    NativeQName, /* QName. */
    NativeStackFrame, /* flash.sampler::StackFrame. */
    NativeSample, /* flash.sampler::Sample. */
    NativeNewObjectSample, /* flash.sampler::NewObjectSample. */
    NativeDeleteObjectSample, /* flash.sampler::DeleteObjectSample. */
    NativeContextMenu, /* flash.ui::ContextMenu. */
    NativeApplicationDomain, /* flash.system::ApplicationDomain. */
    NativeSecurityDomain, /* flash.system::SecurityDomain. */
    NativeLoaderContext, /* flash.system::LoaderContext. */
    NativeKeyboard, /* flash.ui::Keyboard. */
    NativeMouse, /* flash.ui::Mouse. */
    NativeSystem, /* flash.system::System. */
    NativeCapabilities, /* flash.system::Capabilities. */
    NativeFSCommand, /* flash.system::FSCommand. */
    NativeAccessibility, /* flash.accessibility::Accessibility. */
    NativeXmlNode, /* flash.xml::XMLNode. */
    NativeXmlDocument, /* flash.xml::XMLDocument. */
    NativeXmlParser, /* flash.xml::XMLParser. */
    NativeFileReference, /* flash.net::FileReference. */
    NativeFileReferenceList, /* flash.net::FileReferenceList. */
    NativeNetConnection, /* flash.net::NetConnection. */
    NativeNetStream, /* flash.net::NetStream. */
    NativeXmlSocket, /* flash.net::XMLSocket. */
    NativeLocalConnection, /* flash.net::LocalConnection. */
    NativeSharedObject, /* flash.net::SharedObject. */
    NativeSecurity, /* flash.system::Security. */
    NativeExternalInterface, /* flash.external::ExternalInterface. */
    NativeCamera, /* flash.media::Camera. */
    NativeMicrophone, /* flash.media::Microphone. */
    NativeURLLoader, /* flash.net::URLLoader. */
    NativeURLStream, /* flash.net::URLStream. */
    NativeResponder, /* flash.net::Responder. */
    NativeDictionary, /* flash.utils::Dictionary. */
    NativeStyleSheet, /* flash.text::StyleSheet. */
    NativeSoundMixer, /* flash.media::SoundMixer. */
    NativeMorphShape, /* flash.display::MorphShape. */
    NativeAVM1Movie, /* flash.display::AVM1Movie. */
    NativeAccessibilityImplementation, /* flash.accessibility::AccessibilityImplementation. */
    NativeSetIntervalTimer, /* flash.utils::SetIntervalTimer. */
    NativeIME, /* flash.system::IME. */
    NativeTraceClass, /* flash.trace::Trace. */
    NativeSound, /* flash.media::Sound. */
    NativeSoundChannel, /* flash.media::SoundChannel. */
    NativeVideo, /* flash.media::Video. */
    NativeStaticText, /* flash.text::StaticText. */
    NativeTextSnapshot, /* flash.text::TextSnapshot. */
    NativeDynamicPropertyOutput, /* flash.net::DynamicPropertyOutput. */
    NativeIDynamicPropertyOutput, /* flash.net::IDynamicPropertyOutput. */
    NativeIDynamicPropertyWriter, /* flash.net::IDynamicPropertyWriter. */
    NativeIExternalizable, /* flash.utils::IExternalizable. */
    NativeObjectInput, /* flash.utils::ObjectInput. */
    NativeObjectOutput, /* flash.utils::ObjectOutput. */
    NativeProxy, /* flash.utils::Proxy. */
    NativeSocket, /* flash.net::Socket. */
    NativeWeakFunctionClosure, /* flash.events::WeakFunctionClosure. */
    NativeWeakMethodClosure, /* flash.events::WeakMethodClosure. */
    NativePrintJob, /* flash.printing::PrintJob. */
    NativeTextRenderer, /* flash.text::TextRenderer. */
    NativeCustomActions, /* adobe.utils::CustomActions. */
    NativeXmlUi, /* adobe.utils::XMLUI. */
    NativeProductManager, /* adobe.utils::ProductManager. */
    NativeClearSamples, /* flash.sampler::clearSamples. */
    NativeStartSampling, /* flash.sampler::startSampling. */
    NativePauseSampling, /* flash.sampler::pauseSampling. */
    NativeStopSampling, /* flash.sampler::stopSampling. */
    NativeGetSamples, /* flash.sampler::getSamples. */
    NativeGetSampleCount, /* flash.sampler::getSampleCount. */
    NativeGetSize, /* flash.sampler::getSize. */
    NativeGetMemberNames, /* flash.sampler::getMemberNames. */
    NativeGetInvocationCount, /* flash.sampler::getInvocationCount. */
    NativeGetGetterInvocationCount, /* flash.sampler::getGetterInvocationCount. */
    NativeGetSetterInvocationCount, /* flash.sampler::getSetterInvocationCount. */
    NativeIsGetterSetter, /* flash.sampler::isGetterSetter. */
    NativeSamplerInvocationCount, /* flash.sampler::_getInvocationCount. */
    NativeFscommand, /* flash.system::fscommand. */
    NativeNavigateToURL, /* flash.net::navigateToURL. */
    NativeRegisterClassAlias, /* flash.net::registerClassAlias. */
    NativeGetClassByAlias, /* flash.net::getClassByAlias. */
    NativeSendToURL, /* flash.net::sendToURL. */
    NativeDescribeType, /* flash.utils::describeType. */
    NativeProfile, /* flash.profiler::profile. */
    NativeEnterDebugger, /* flash.debugger::enterDebugger. */
    NativeShowRedrawRegions, /* flash.profiler::showRedrawRegions. */
    NativeHeapDump, /* flash.profiler::heapDump. */
    NativeMMExecute, /* adobe.utils::MMExecute. */
    NativeMMEndCommand, /* adobe.utils::MMEndCommand. */
    NativeAS3Namespace, /* Public AS3 builtin namespace value. */
    NativeFlashProxyNamespace, /* flash.utils.flash_proxy namespace value. */
    NativeVector, /* __AS3__.vec::Vector generic factory. */
    NativeVectorInt, /* Vector.<int> class token. */
    NativeVectorUInt, /* Vector.<uint> class token. */
    NativeVectorNumber, /* Vector.<Number> class token. */
    NativeVectorAny, /* Vector.<*> class token. */
    NativeVectorObject, /* Vector.<Object> class token. */
    NativeVectorSpatial, /* Vector.<flash.geom.Vector3D> class token. */
    NativeProjection, /* flash.geom.PerspectiveProjection. */
    NativeUtils3D, /* Static flash.geom.Utils3D operations. */
    NativeVector3D, /* flash.geom.Vector3D. */
    NativeMatrix3D, /* flash.geom.Matrix3D. */
    NativeOrientation3D, /* flash.geom.Orientation3D. */
    NativeVectorNestedInt, /* Vector.<Vector.<int>> class token. */
    NativeVectorNestedUInt, /* Vector.<Vector.<uint>> class token. */
    NativeVectorNestedNumber, /* Vector.<Vector.<Number>> class token. */
    NativeVectorNestedAny, /* Vector.<Vector.<*>> class token. */
    NativeVectorNestedObject, /* Vector.<Vector.<Object>> class token. */
    NativeVectorNestedSpatial, /* Vector.<Vector.<flash.geom.Vector3D>> class token. */
    NativeGraphicsPathCommand, /* flash.display.GraphicsPathCommand. */
    NativeGraphicsPathWinding, /* flash.display.GraphicsPathWinding. */
    NativeTriangleCulling, /* flash.display.TriangleCulling. */
    NativeGraphicsPath, /* flash.display.GraphicsPath. */
    NativeGraphicsTrianglePath, /* flash.display.GraphicsTrianglePath. */
    NativeGraphicsSolidFill, /* flash.display.GraphicsSolidFill. */
    NativeGraphicsEndFill, /* flash.display.GraphicsEndFill. */
    NativeIGraphicsData, /* flash.display.IGraphicsData. */
    NativeIGraphicsPath, /* flash.display.IGraphicsPath. */
    NativeIGraphicsFill, /* flash.display.IGraphicsFill. */
    NativeVectorGraphicsData, /* Vector.<flash.display.IGraphicsData>. */
    NativeVectorGraphicsPath, /* Vector.<flash.display.IGraphicsPath>. */
    NativeVectorGraphicsFill, /* Vector.<flash.display.IGraphicsFill>. */
    NativeGraphicsBitmapFill, /* flash.display.GraphicsBitmapFill. */
    NativeGraphicsGradientFill, /* flash.display.GraphicsGradientFill. */
    NativeGraphicsStroke, /* flash.display.GraphicsStroke. */
    NativeIGraphicsStroke, /* flash.display.IGraphicsStroke. */
    NativeVectorGraphicsStroke, /* Vector.<flash.display.IGraphicsStroke>. */
    NativeSampleDataEvent, /* flash.events::SampleDataEvent (SWF 10). */
    /* EN: Append FTE tokens without changing earlier native IDs.
     * RU: Добавить FTE в конец, сохраняя прежние нативные ID. */
    NativeBreakOpportunity,
    NativeCFFHinting,
    NativeDigitCase,
    NativeDigitWidth,
    NativeFontLookup,
    NativeFontPosture,
    NativeFontWeight,
    NativeJustificationStyle,
    NativeKerning,
    NativeLigatureLevel,
    NativeLineJustification,
    NativeRenderingMode,
    NativeTabAlignment,
    NativeTextBaseline,
    NativeTextLineCreationResult,
    NativeTextLineValidity,
    NativeTextRotation,
    NativeTypographicCase,
    NativeFontDescription, /* flash.text.engine::FontDescription. */
    NativeElementFormat, /* flash.text.engine::ElementFormat. */
    NativeContentElement, /* flash.text.engine::ContentElement. */
    NativeTextElement, /* flash.text.engine::TextElement. */
    NativeGraphicElement, /* flash.text.engine::GraphicElement. */
    NativeVectorContentElement, /* Vector.<flash.text.engine.ContentElement>. */
    NativeFontMetrics, /* flash.text.engine::FontMetrics. */
    NativeGroupElement, /* flash.text.engine::GroupElement. */
    NativeTabStop, /* flash.text.engine::TabStop. */
    NativeTextJustifier, /* Abstract justification configuration / Абстрактная конфигурация. */
    NativeSpaceJustifier, /* Space-based justification / Выравнивание пробелами. */
    NativeEastAsianJustifier, /* East Asian justification / Восточноазиатское выравнивание. */
    NativeTextBlock, /* Text block owner / Владелец текстового блока. */
    NativeVectorTabStop, /* Vector.<flash.text.engine.TabStop>. */
    NativeTextLine, /* Created by TextBlock / Создаётся TextBlock. */
    NativeShader, /* Shader owner / Владелец шейдера. */
    NativeShaderData, /* Managed PBJ metadata / Управляемые метаданные PBJ. */
    NativeShaderParameter, /* Register descriptor / Описание регистра. */
    NativeShaderInput, /* Texture descriptor / Описание текстуры. */
    NativeShaderParameterType, /* Type constants / Константы типов. */
    NativeShaderPrecision, /* Precision constants / Константы точности. */
    NativeShaderJob, /* Synchronous shader job / Синхронное задание Shader. */
    NativeShaderFilter, /* Shader filter / Шейдерный фильтр. */
    NativeShaderEvent, /* EN: Managed completion payload. / RU: Управляемые данные завершения. */
    NativeGraphicsShaderFill, /* EN: Managed Shader/Matrix record. / RU: Запись Shader/Matrix. */
    NativeTouchEvent, /* EN: FP10.1 touch payload. RU: Данные касания FP10.1. */
    NativeMultitouch, NativeMultitouchInputMode, /* EN: FP10.1 host input policy. RU: Политика ввода FP10.1. */
    NativeGestureEvent, NativeGesturePhase, NativeTransformGestureEvent, NativePressAndTapGestureEvent,
    NativeVectorString, NativeVectorNestedString, /* EN: Exact String bindings. RU: Точные типы String. */
    NativeMouseCursor, /* EN: FP10.0 standard cursor constants. RU: Константы курсора FP10.0. */
    NativeVectorBitmapData, /* EN: Exact Vector.<BitmapData>. RU: Точный Vector.<BitmapData>. */
    NativeMouseCursorData, /* EN: FP10.2 cursor frames. RU: Кадры курсора FP10.2. */
    NativeStageVideoAvailabilityEvent, /* EN: Availability event. RU: Событие доступности. */
    NativeStageVideoEvent, /* EN: Render status event. RU: Событие состояния вывода. */
    NativeStageVideoAvailability, /* EN: Availability constants. RU: Константы доступности. */
    NativeStageVideo, /* EN: Stage-owned video plane. RU: Видеоплоскость Stage. */
    NativeVectorStageVideo, /* EN: Typed list of planes. RU: Типизированный список плоскостей. */
    NativeMicrophoneEnhancedOptions, NativeMicrophoneEnhancedMode, /* EN: FP10.3 capture. RU: Захват FP10.3. */
    NativeOutputProgressEvent, /* EN: FP11.0 output progress. RU: Прогресс вывода FP11.0. */
    NativeStage3D, /* EN: Stage-owned 3D plane. RU: 3D-плоскость Stage. */
    NativeContext3D, /* EN: Owned graphics context. RU: Графический контекст. */
    NativeVectorStage3D, /* EN: Fixed plane list type. RU: Тип списка плоскостей. */
    NativeContext3DRenderMode, /* EN: Mode constants. RU: Константы режима. */
    NativeVertexBuffer3D, /* EN: Managed vertex buffer. RU: Буфер вершин. */
    NativeIndexBuffer3D, /* EN: Managed index buffer. RU: Буфер индексов. */
    NativeTextureBase, /* EN: Abstract texture base. RU: Базовая текстура. */
    NativeTexture, /* EN: Managed 2D texture. RU: Двумерная текстура. */
    NativeCubeTexture, /* EN: Managed cube texture. RU: Кубическая текстура. */
    NativeContext3DTextureFormat, /* EN: Texture format constants. RU: Константы формата. */
    NativeProgram3D, /* EN: Managed AGAL program. RU: Управляемая программа AGAL. */
    NativeContext3DProgramType, /* EN: Program stage constants. RU: Константы стадии программы. */
    NativeContext3DVertexBufferFormat, /* EN: Vertex formats. RU: Форматы вершин. */
    NativeContext3DTriangleFace, /* EN: Culling constants. RU: Константы отсечения граней. */
    NativeContext3DCompareMode, /* EN: Depth comparisons. RU: Сравнения глубины. */
    NativeContext3DClearMask, /* EN: Clear bits. RU: Биты очистки. */
    NativeContext3DBlendFactor, /* EN: Blend multipliers. RU: Множители смешивания. */
    NativeContext3DStencilAction, /* EN: S8 action constants. RU: Константы операций S8. */
    NativeCompressionAlgorithm, /* EN/RU: ByteArray algorithm constants / Константы алгоритмов. */
    NativeStandardWorker, /* Standard Worker / Стандартный Worker. */
    NativeStandardWorkerDomain, /* Worker registry / Реестр Worker. */
    NativeStandardWorkerState, /* State constants / Константы состояния. */
    NativeVectorStandardWorker, /* Typed snapshot / Типизированный снимок. */
    NativeStandardMessageChannel, /* Standard queue / Стандартная очередь. */
    NativeStandardMessageChannelState, /* Channel states / Состояния канала. */
    NativeStandardMutex, /* Standard recursive mutex / Стандартный рекурсивный mutex. */
    NativeStandardCondition, /* Standard condition / Стандартное условие. */
    NativeContext3DProfile, /* EN: Versioned profile constants. RU: Константы профиля по версии. */
    NativeContext3DBufferUsage, /* EN: FP12 geometry use hints. RU: Подсказки использования геометрии FP12. */
    NativeRectangleTexture, /* EN: FP11.8 NPOT texture. RU: Текстура NPOT FP11.8. */
    NativeContext3DWrapMode, /* EN: Versioned address constants. RU: Константы адресации. */
    NativeContext3DTextureFilter, /* EN: Texture filter constants. RU: Константы фильтра. */
    NativeContext3DMipFilter, /* EN: Mip filter constants. RU: Константы mip. */
    NativeGameInput, /* Controller entry class / Входной класс контроллеров. */
    NativeGameInputDevice, /* Connected device / Устройство. */
    NativeGameInputControl, /* Control descriptor and sample / Контрол и выборка. */
    NativeGameInputEvent, /* Controller device event / Событие контроллера. */
    NativeAudioDeviceManager,
    NativeAudioOutputChangeReason,
    NativeAudioOutputChangeEvent, /* FP27 audio output / Аудиовыход FP27. */
    NativePermissionStatus, /* AIR status constants / Константы состояния AIR. */
    NativePermissionEvent /* AIR permission event / Событие разрешений AIR. */
};


/* EN: A resolved namespace entry with ABC-local identity.
 * RU: Запись пространства имён с идентификатором в пределах ABC. */
struct Namespace
{
    size_t identity;           /* Canonical pool index; private entries keep their own index. */
    size_t package;            /* Interned package namespace in the movie domain, or zero. */
    size_t id;                 /* Unique movie-local identity for instance lookup. */
    unsigned long uri;         /* String index of the exact namespace URI. */
    unsigned int kind;         /* Encoded namespace kind. */
    unsigned int packages;     /* Approved host package flags; zero for other namespaces. */
};


/* EN: A contiguous range of namespace references owned by Names.
 * RU: Непрерывный диапазон ссылок на пространства, принадлежащий Names. */
struct NamespaceSet
{
    size_t first;      /* First index in namespace_members. */
    size_t count;      /* Number of concrete namespace references. */
    bool any_namespace; /* The set contains the wildcard namespace index zero. */
};


/* EN: Static name information usable by the profile's linker.
 * RU: Статическое имя, поддерживаемое связыванием этого профиля. */
struct Name
{
    unsigned long text;  /* String index; zero for wildcard or unsupported runtime name. */
    unsigned long attribute_text; /* XML attribute spelling, outside ordinary traits. */
    unsigned long space; /* Namespace index for QName or set index for Multiname. */
    unsigned long generic_base; /* TypeName base index; zero for all ordinary names. */
    unsigned long generic_argument; /* TypeName parameter index; zero denotes wildcard *. */
    Type type;           /* Scalar type if builtin_type is true. */
    GlobalNative native; /* Recognized global name, independent of user traits. */
    bool qualified;      /* Named QName rather than namespace-set Multiname. */
    bool public_member;  /* The lookup includes the empty public namespace. */
    bool byte_array_member; /* The name includes a native binary I/O interface namespace. */
    bool dispatcher_member; /* The name includes the exact IEventDispatcher namespace. */
    bool as3_member;     /* The name includes the AS3 builtin namespace. */
    bool late_member;    /* Local name is on the operand stack. */
    bool late_namespace; /* Namespace is on the operand stack. */
    bool builtin_type;   /* The name denotes a recognized scalar type. */
    bool xml_attribute;  /* QNameA or MultinameA lookup. */
    bool xml_wildcard;   /* Static wildcard local name. */
    bool xml_any_namespace; /* QName uses namespace zero, denoting any namespace. */
};


/* EN: Parsed names, scoped to one ABC and borrowing only its string data.
 * RU: Разобранные имена одного ABC, использующие его строки без копирования. */
struct Names
{
    fvm_detail::vector<Namespace> spaces;      /* Index by namespace pool. */
    fvm_detail::vector<NamespaceSet> sets;     /* Index by namespace-set pool. */
    fvm_detail::vector<size_t> namespace_members; /* Canonical indices of set entries. */
    fvm_detail::vector<Name> values;           /* Index by multiname pool. */
};


/* EN: Read names from data, using strings decoded from the same layout.
 * Charge table storage to limit. All borrowed bytes belong to data.
 * RU: Прочитать имена data по layout и ранее прочитанным strings.
 * Размер таблиц списывается из limit. Байты принадлежат data. */
FVM_Result read_names(const unsigned char *data, size_t size, const FVM_ABCLayout &layout,
                      const fvm_detail::vector<FVM_Value> &strings, size_t &limit, Names &out);


/* EN: Validate all retained TypeName links, including forward references and
 * cycles, using at most limit temporary bytes; does not resolve runtime classes.
 * RU: Проверить все ссылки TypeName, включая ссылки вперёд и циклы,
 * используя не более limit временных байтов; не разрешает классы исполнения. */
FVM_Result validate_generic_names(const Names &names, size_t limit);


/* EN: Resolve a type index in names, rejecting unknown types for execution.
 * RU: Разрешить индекс типа в names. Неизвестные типы пока не исполняются. */
FVM_Result type_at(const Names &names, unsigned long index, Type &out);
}
#endif
