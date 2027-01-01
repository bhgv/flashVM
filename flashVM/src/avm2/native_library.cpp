/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native class and function registry for the Player 9 library group.
 * RU: Реестр нативных классов и функций этой группы библиотеки Player 9.
 */
#include "fre_status.hpp"
#include "standard_workers.hpp"
#include "proxy.hpp"
#include "amf_contracts.hpp"
#include "native_library.hpp"
#include "builtin_names.hpp"
#include "display_options.hpp"
#include "core_members.hpp"
#include "graphics_data_value.hpp"
#include "library_values.hpp"
#include "library_services.hpp"
#include "loader_state.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Class identity, reference type and exact namespace spelling.
 * RU: Идентификатор класса, тип ссылки и точное имя пространства. */
struct LibraryClass
{
    GlobalNative id;   /* Native token. */
    Type type;         /* Verified operand type. */
    unsigned int pkg;  /* Exact package bit. */
    const char *qualified; /* Reflection spelling. */
};


/* EN: Function identity and signature's supported argument range.
 * RU: Идентификатор функции и допустимое число аргументов. */
struct LibraryFunction
{
    GlobalNative id;   /* Native token. */
    unsigned int pkg;  /* Exact package bit. */
    const char *name;  /* Counted-name comparison target. */
    size_t minimum;    /* Mandatory argument count. */
    size_t maximum;    /* Accepted argument count. */
};

#include "native_library_table.inc"


/* EN: Return the local portion of the qualified class spelling.
 * RU: Вернуть короткую часть полного имени класса. */
const char *local_name(const char *qualified)
{
    const char *split = std::strchr(qualified, ':');
    return split ? split + 2 : qualified;
}


/* EN: Borrow a constant class descriptor for a checked token.
 * RU: Заимствовать постоянное описание класса для проверенного маркера. */
const LibraryClass &class_entry(GlobalNative id)
{
    /* EN: Registry entries may be appended outside contiguous token ranges.
     * RU: Записи реестра могут добавляться за пределами непрерывных диапазонов. */
    /* EN: The old indexed ranges end before appended input classes.
     * RU: Прежние индексируемые диапазоны до новых классов ввода. */
    const size_t total = sizeof(LibraryClasses) / sizeof(*LibraryClasses);
    const size_t count = total - 37U;
    if (id == NativeExtensionContext || id == NativeExtensionInfo)
    {
        return LibraryClasses[total - (id == NativeExtensionInfo ? 1U : 2U)];
    }
    if (id == NativeAudioDeviceManager || id == NativeAudioOutputChangeReason)
    {
        return LibraryClasses[count + 33U + (id - NativeAudioDeviceManager)];
    }
    if (id >= NativeGameInput && id <= NativeGameInputControl)
    {
        return LibraryClasses[count + 30U + (id - NativeGameInput)];
    }
    if (id >= NativeContext3DWrapMode && id <= NativeContext3DMipFilter)
    {
        return LibraryClasses[count + 27U + (id - NativeContext3DWrapMode)];
    }
    if (id == NativeRectangleTexture)
    {
        return LibraryClasses[count + 26U];
    }
    if (id == NativeContext3DBufferUsage)
    {
        return LibraryClasses[count + 25U];
    }
    if (id == NativeContext3DProfile)
    {
        return LibraryClasses[count + 24U];
    }
    if (id == NativeContext3DStencilAction)
    {
        return LibraryClasses[count + 23U];
    }
    if (id == NativeContext3DBlendFactor)
    {
        return LibraryClasses[count + 22U];
    }
    if (id == NativeContext3DClearMask || id == NativeContext3DCompareMode)
    {
        return LibraryClasses[count + (id == NativeContext3DClearMask ? 21U : 20U)];
    }
    if (id == NativeContext3DTriangleFace)
    {
        return LibraryClasses[count + 19U];
    }
    if (id == NativeContext3DVertexBufferFormat)
    {
        return LibraryClasses[count + 18U];
    }
    if (id == NativeContext3DProgramType)
    {
        return LibraryClasses[count + 17U];
    }
    if (id == NativeProgram3D)
    {
        return LibraryClasses[count + 16U];
    }
    if (id >= NativeTextureBase && id <= NativeContext3DTextureFormat)
    {
        return LibraryClasses[count + 12U + id - NativeTextureBase];
    }
    if (id == NativeVertexBuffer3D || id == NativeIndexBuffer3D)
    {
        return LibraryClasses[count + (id == NativeVertexBuffer3D ? 10U : 11U)];
    }
    if (id == NativeStage3D || id == NativeContext3D || id == NativeContext3DRenderMode)
    {
        return LibraryClasses[count + (id == NativeStage3D ? 7U : id == NativeContext3D ? 8U : 9U)];
    }
    if (id == NativeMicrophoneEnhancedOptions || id == NativeMicrophoneEnhancedMode)
    {
        return LibraryClasses[count + (id == NativeMicrophoneEnhancedOptions ? 5U : 6U)];
    }
    if (id == NativeStageVideo)
    {
        return LibraryClasses[count + 4U];
    }
    if (id == NativeMouseCursorData)
    {
        return LibraryClasses[count + 3U];
    }
    if (id == NativeMouseCursor)
    {
        return LibraryClasses[count + 2U];
    }
    if (id == NativeMultitouch || id == NativeMultitouchInputMode)
    {
        return LibraryClasses[count + (id == NativeMultitouchInputMode ? 1U : 0U)];
    }
    if (id == NativeGraphicsShaderFill)
    {
        return LibraryClasses[count - 1];
    }
    const size_t shader_end = count - 2;
    if (shader_class(id))
    {
        return LibraryClasses[shader_end - (NativeShaderFilter - id)];
    }
    const size_t shader_count = NativeShaderFilter - NativeShader + 1U;
    if (id >= NativeFontMetrics && id <= NativeTextBlock)
    {
        return LibraryClasses[shader_end - shader_count - (NativeTextBlock - id)];
    }
    if (id >= NativeFontDescription && id <= NativeGraphicElement)
    {
        const size_t index = NativeProductManager - NativeNamespace + 1 +
            NativeIGraphicsFill - NativeGraphicsPath + 1 + NativeIGraphicsStroke - NativeGraphicsBitmapFill + 1 +
            id - NativeFontDescription;
        return LibraryClasses[index];
    }
    if (id >= NativeGraphicsBitmapFill && id <= NativeIGraphicsStroke)
    {
        return LibraryClasses[NativeProductManager - NativeNamespace + 1 +
            NativeIGraphicsFill - NativeGraphicsPath + 1 + id - NativeGraphicsBitmapFill];
    }
    const size_t index = id >= NativeGraphicsPath ?
        static_cast<size_t>(NativeProductManager - NativeNamespace + 1 + id - NativeGraphicsPath) :
        static_cast<size_t>(id - NativeNamespace);
    return LibraryClasses[index];
}


/* EN: Borrow a constant function descriptor for a checked token.
 * RU: Заимствовать постоянное описание функции для проверенного маркера. */
const LibraryFunction &function_entry(GlobalNative id)
{
    return LibraryFunctions[id - NativeClearSamples];
}
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
bool library_name(const FVM_Value &name, unsigned int packages, Name &out)
{
    if (standard_worker_name(name, packages, out))
    {
        return true;
    }
    for (size_t i = 0; i < sizeof(LibraryClasses) / sizeof(*LibraryClasses); ++i)
    {
        const LibraryClass &entry = LibraryClasses[i];
        if ((packages & entry.pkg) && core_name(name, local_name(entry.qualified)))
        {
            out.native = entry.id;
            out.type = entry.type;
            out.builtin_type = entry.type != AnyType;
            return true;
        }
    }
    for (size_t i = 0; i < sizeof(LibraryFunctions) / sizeof(*LibraryFunctions); ++i)
    {
        const LibraryFunction &entry = LibraryFunctions[i];
        if ((packages & entry.pkg) && core_name(name, entry.name))
        {
            out.native = entry.id;
            return true;
        }
    }
    if ((packages & PublicPackage) && core_name(name, "AS3"))
    {
        out.native = NativeAS3Namespace;
        return true;
    }
    if ((packages & UtilsPackage) && core_name(name, "flash_proxy"))
    {
        out.native = NativeFlashProxyNamespace;
        return true;
    }
    return false;
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
bool library_class(GlobalNative id)
{
    return id == NativeExtensionInfo || id == NativeExtensionContext || id == NativeAudioDeviceManager || id == NativeAudioOutputChangeReason || standard_worker_class(id) || (id >= NativeGameInput && id <= NativeGameInputControl) || (id >= NativeContext3DWrapMode && id <= NativeContext3DMipFilter) || id == NativeRectangleTexture || id == NativeContext3DBufferUsage || id == NativeContext3DProfile || id == NativeContext3DStencilAction || id == NativeContext3DBlendFactor || id == NativeContext3DCompareMode || id == NativeContext3DClearMask || id == NativeContext3DTriangleFace || id == NativeContext3DVertexBufferFormat || id == NativeContext3DProgramType || id == NativeProgram3D || (id >= NativeTextureBase && id <= NativeContext3DTextureFormat) ||
        id == NativeVertexBuffer3D || id == NativeIndexBuffer3D ||
        id == NativeStage3D || id == NativeContext3D || id == NativeContext3DRenderMode ||
        id == NativeMicrophoneEnhancedOptions || id == NativeMicrophoneEnhancedMode ||
        id == NativeStageVideo || id == NativeMouseCursorData || id == NativeMouseCursor || id == NativeMultitouch || id == NativeMultitouchInputMode ||
        id == NativeGraphicsShaderFill || shader_class(id) || (id >= NativeFontMetrics && id <= NativeTextBlock) || (id >= NativeFontDescription && id <= NativeGraphicElement) || (id >= NativeNamespace && id <= NativeProductManager) ||
        (id >= NativeGraphicsPath && id <= NativeIGraphicsFill) || (id >= NativeGraphicsBitmapFill && id <= NativeIGraphicsStroke);
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
Type library_type(GlobalNative id)
{
    return standard_worker_class(id) ? standard_worker_type(id) : library_class(id) ? class_entry(id).type : option_reference_type(id);
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
const char *library_class_name(GlobalNative id)
{
    return standard_worker_class(id) ? standard_worker_class_name(id) : library_class(id) ? class_entry(id).qualified : 0;
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
GlobalNative library_base(GlobalNative id)
{
    switch (id)
    {
    case NativeIGraphicsData:
    case NativeIGraphicsPath:
    case NativeIGraphicsFill:
    case NativeIGraphicsStroke:
        return NoNative;
    case NativeSpaceJustifier:
    case NativeEastAsianJustifier:
        return NativeTextJustifier;
    case NativeTextElement:
    case NativeGraphicElement:
    case NativeGroupElement:
        return NativeContentElement;
    case NativeVideo:
    case NativeStaticText:
    case NativeMorphShape:
        return NativeDisplayObject;
    case NativeAVM1Movie:
        return NativeDisplayObject;
    case NativeSetIntervalTimer:
        return NativeTimer;
    case NativeXmlDocument:
        return NativeXmlNode;
    case NativeIME:
    case NativeSound:
    case NativeSoundChannel:
    case NativeURLStream:
    case NativeURLLoader:
    case NativeStyleSheet:
    case NativeFileReference:
    case NativeFileReferenceList:
    case NativeNetConnection:
    case NativeNetStream:
    case NativeXmlSocket:
    case NativeSocket:
    case NativePrintJob:
    case NativeProductManager:
    case NativeLocalConnection:
    case NativeSharedObject:
    case NativeCamera:
    case NativeMicrophone:
    case NativeContextMenu:
    case NativeShaderJob:
    case NativeStandardWorker:
    case NativeStandardMessageChannel:
    case NativeAudioDeviceManager:
    case NativeGameInput:
    case NativeGameInputControl:
    case NativeStageVideo:
    case NativeExtensionContext:
    case NativeStage3D:
    case NativeContext3D:
    case NativeTextureBase:
        return NativeEventDispatcher;
    case NativeTexture:
    case NativeCubeTexture:
    case NativeRectangleTexture:
        return NativeTextureBase;
    case NativeShaderFilter:
        return NativeBitmapFilter;
    case NativeNewObjectSample:
    case NativeDeleteObjectSample:
        return NativeSample;
    default:
        return NativeObject;
    }
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
bool library_reference(Type type)
{
    return type == ExtensionInfoType || type == ExtensionContextType || type == PermissionStatusType || type == AudioDeviceManagerType || type == AudioOutputChangeReasonType || (type >= GameInputType && type <= GameInputControlType) || type == StandardMutexType || type == StandardConditionType || type == StandardMessageChannelType || type == StandardWorkerType || type == StandardWorkerDomainType || type == Program3DType || type == TextureBaseType || type == TextureType || type == CubeTextureType || type == RectangleTextureType ||
        type == VertexBuffer3DType || type == IndexBuffer3DType ||
        type == Stage3DType || type == Context3DType || type == MicrophoneEnhancedOptionsType || type == StageVideoType || type == StageVideoAvailabilityType || type == MouseCursorDataType || type == GraphicsShaderFillType || (type >= ShaderType && type <= ShaderFilterType) || (type >= FontMetricsType && type <= TextBlockType) || (type >= FontDescriptionType && type <= GraphicElementType) || (type >= NamespaceValueType && type <= ProductManagerType) ||
        (type >= ActionScriptVersionType && type <= ObjectEncodingType) || type == IMEType ||
        (type >= GraphicsPathType && type <= IGraphicsFillType) || (type >= GraphicsBitmapFillType && type <= IGraphicsStrokeType);
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
bool library_instance(FVM_Context *context, const FVM_Value &receiver, Type type)
{
    if (type == ProxyType)
    {
        return proxy_instance(context, receiver);
    }
    const GlobalNative id = library_value_id(context, receiver);
    /* EN: These empty interfaces cover admitted native records only.
     * RU: Эти пустые интерфейсы охватывают только допущенные нативные записи. */
    if (type == IGraphicsDataType)
    {
        return graphics_data_object(id);
    }
    if (type == IGraphicsPathType)
    {
        return id == NativeGraphicsPath || id == NativeGraphicsTrianglePath;
    }
    if (type == IGraphicsStrokeType)
    {
        return id == NativeGraphicsStroke;
    }
    if (type == IGraphicsFillType)
    {
        return id == NativeGraphicsShaderFill || id == NativeGraphicsSolidFill || id == NativeGraphicsEndFill || (id >= NativeGraphicsBitmapFill && id <= NativeGraphicsGradientFill);
    }
    if (type == IDynamicPropertyOutputType || type == IDynamicPropertyWriterType || type == IExternalizableType)
    {
        return (type == IDynamicPropertyOutputType && id == NativeDynamicPropertyOutput) ||
            amf_implements(context, receiver, type);
    }
    return id != NoNative && (library_type(id) == type || (type == XmlNodeType && id == NativeXmlDocument) ||
        (type == TextureBaseType && library_base(id) == NativeTextureBase) ||
        (type == SampleType && library_base(id) == NativeSample) ||
        (type == ContentElementType && library_base(id) == NativeContentElement) ||
        (type == TextJustifierType && library_base(id) == NativeTextJustifier));
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
GlobalNative library_value_id(FVM_Context *context, const FVM_Value &receiver)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != context)
    {
        return NoNative;
    }
    if (receiver.object->resource_kind == FVM_RESOURCE_AVM2_EVENT_DISPATCHER &&
        receiver.object->indexed.get(FvmFreAirSlot))
    {
        return NativeExtensionContext;
    }
    return receiver.object->resource_kind == FVM_RESOURCE_AVM2_LIBRARY_VALUE ?
        static_cast<GlobalNative>(load_slot(receiver.object, LibraryId).number) : service_value_id(context, receiver.object);
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result new_library_value(FVM_Context *context, GlobalNative id, FVM_Value &out)
{
    FVM_Object *value = 0;
    const FVM_Result result = fvm_object_create(context, &value);
    if (result == FVM_OK)
    {
        value->resource_kind = FVM_RESOURCE_AVM2_LIBRARY_VALUE;
        value->indexed[LibraryId] = number(id);
        out = object(value);
    }
    return result;
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
bool library_namespace(GlobalNative id)
{
    return id == NativeAS3Namespace || id == NativeFlashProxyNamespace;
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
bool library_function(GlobalNative id)
{
    return id >= NativeClearSamples && id <= NativeMMEndCommand;
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
GlobalNative library_bound_function(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(LibraryFunctions) / sizeof(*LibraryFunctions); ++i)
    {
        if (core_name(name, LibraryFunctions[i].name))
        {
            return LibraryFunctions[i].id;
        }
    }
    return NoNative;
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
const char *library_function_name(GlobalNative id)
{
    return function_entry(id).name;
}


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
size_t library_function_arity(GlobalNative id)
{
    return function_entry(id).maximum;
}
}
