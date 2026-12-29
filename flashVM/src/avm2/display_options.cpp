/* Copyright (c) 2026 bhgv
 * EN: Share option class identities among ABC, reflection and property access.
 * RU: Использовать общие классы параметров в ABC, рефлексии и доступе к свойствам.
 */
#include "display_options.hpp"
#include "byte_array.hpp"
#include "flashvm/graphics_path.h"
#include "filters.hpp"
#include "text_field.hpp"
#include "builtin_names.hpp"
#include "core_members.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "native_prototypes.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_effects.hpp"
#include "../render/display_effects.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{
struct OptionClass
{
    unsigned int package;   /* Approved ABC package flag. */
    const char *qualified;  /* Exact package and class spelling. */
};

/* EN: Index by native ID in names.hpp order. DesktopIDE also reads these package rows.
 * RU: Индекс по ID в порядке names.hpp. DesktopIDE тоже читает эти записи пакета. */
const OptionClass EngineNames[] = {
    {TextEnginePackage, "flash.text.engine::BreakOpportunity"},
    {TextEnginePackage, "flash.text.engine::CFFHinting"},
    {TextEnginePackage, "flash.text.engine::DigitCase"},
    {TextEnginePackage, "flash.text.engine::DigitWidth"},
    {TextEnginePackage, "flash.text.engine::FontLookup"},
    {TextEnginePackage, "flash.text.engine::FontPosture"},
    {TextEnginePackage, "flash.text.engine::FontWeight"},
    {TextEnginePackage, "flash.text.engine::JustificationStyle"},
    {TextEnginePackage, "flash.text.engine::Kerning"},
    {TextEnginePackage, "flash.text.engine::LigatureLevel"},
    {TextEnginePackage, "flash.text.engine::LineJustification"},
    {TextEnginePackage, "flash.text.engine::RenderingMode"},
    {TextEnginePackage, "flash.text.engine::TabAlignment"},
    {TextEnginePackage, "flash.text.engine::TextBaseline"},
    {TextEnginePackage, "flash.text.engine::TextLineCreationResult"},
    {TextEnginePackage, "flash.text.engine::TextLineValidity"},
    {TextEnginePackage, "flash.text.engine::TextRotation"},
    {TextEnginePackage, "flash.text.engine::TypographicCase"},
};
typedef char EngineNamesMatchTokens[
    sizeof(EngineNames) / sizeof(*EngineNames) == NativeTypographicCase - NativeBreakOpportunity + 1 ? 1 : -1];

const OptionClass Classes[] = {
    {DisplayPackage, "flash.display::ActionScriptVersion"},
    {DisplayPackage, "flash.display::BitmapDataChannel"},
    {DisplayPackage, "flash.display::BlendMode"},
    {DisplayPackage, "flash.display::CapsStyle"},
    {DisplayPackage, "flash.display::JointStyle"},
    {DisplayPackage, "flash.display::LineScaleMode"},
    {DisplayPackage, "flash.display::StageAlign"},
    {DisplayPackage, "flash.display::StageDisplayState"},
    {DisplayPackage, "flash.display::StageQuality"},
    {DisplayPackage, "flash.display::StageScaleMode"},
    {DisplayPackage, "flash.display::SWFVersion"},
    {NetPackage, "flash.net::URLLoaderDataFormat"},
    {NetPackage, "flash.net::URLRequestMethod"},
    {NetPackage, "flash.net::SharedObjectFlushStatus"},
    {SystemPackage, "flash.system::IMEConversionMode"},
    {SystemPackage, "flash.system::SecurityPanel"},
    {TextPackage, "flash.text::AntiAliasType"},
    {TextPackage, "flash.text::GridFitType"},
    {TextPackage, "flash.text::TextColorType"},
    {TextPackage, "flash.text::TextDisplayMode"},
    {TextPackage, "flash.text::TextFormatDisplay"},
    {UiPackage, "flash.ui::KeyLocation"},
    {XmlPackage, "flash.xml::XMLNodeType"},
    {PrintingPackage, "flash.printing::PrintJobOrientation"},
}; /* GlobalNative order, starting at NativeActionScriptVersion. */


/* EN: Bind the public constant to its exact AS3 spelling or native blend selector.
 * RU: Сопоставить публичную константу с точным значением AS3 или нативным режимом смешивания. */
struct OptionConstant
{
    GlobalNative owner; /* Declaring class. */
    const char *name;   /* Counted lookup key. */
    const char *value;  /* String payload, or null for a selector. */
    unsigned number;    /* Numeric payload or native blend selector. */
};

const OptionConstant Constants[] = {
    {NativeStageVideoAvailability, "AVAILABLE", "available", 0},
    {NativeStageVideoAvailability, "UNAVAILABLE", "unavailable", 0},
    {NativeActionScriptVersion, "ACTIONSCRIPT2", 0, 2},
    {NativeActionScriptVersion, "ACTIONSCRIPT3", 0, 3},
    {NativeBitmapDataChannel, "RED", 0, 1},
    {NativeBitmapDataChannel, "GREEN", 0, 2},
    {NativeBitmapDataChannel, "BLUE", 0, 4},
    {NativeBitmapDataChannel, "ALPHA", 0, 8},
    {NativeBlendMode, "NORMAL", 0, FVM_BLEND_NORMAL},
    {NativeBlendMode, "LAYER", 0, FVM_BLEND_LAYER},
    {NativeBlendMode, "MULTIPLY", 0, FVM_BLEND_MULTIPLY},
    {NativeBlendMode, "SCREEN", 0, FVM_BLEND_SCREEN},
    {NativeBlendMode, "LIGHTEN", 0, FVM_BLEND_LIGHTEN},
    {NativeBlendMode, "DARKEN", 0, FVM_BLEND_DARKEN},
    {NativeBlendMode, "DIFFERENCE", 0, FVM_BLEND_DIFFERENCE},
    {NativeBlendMode, "ADD", 0, FVM_BLEND_ADD},
    {NativeBlendMode, "SUBTRACT", 0, FVM_BLEND_SUBTRACT},
    {NativeBlendMode, "INVERT", 0, FVM_BLEND_INVERT},
    {NativeBlendMode, "ALPHA", 0, FVM_BLEND_ALPHA},
    {NativeBlendMode, "ERASE", 0, FVM_BLEND_ERASE},
    {NativeBlendMode, "OVERLAY", 0, FVM_BLEND_OVERLAY},
    {NativeBlendMode, "HARDLIGHT", 0, FVM_BLEND_HARDLIGHT},
    {NativeCapsStyle, "NONE", "none", 0},
    {NativeCapsStyle, "ROUND", "round", 0},
    {NativeCapsStyle, "SQUARE", "square", 0},
    {NativeJointStyle, "BEVEL", "bevel", 0},
    {NativeJointStyle, "MITER", "miter", 0},
    {NativeJointStyle, "ROUND", "round", 0},
    {NativeLineScaleMode, "HORIZONTAL", "horizontal", 0},
    {NativeLineScaleMode, "NONE", "none", 0},
    {NativeLineScaleMode, "NORMAL", "normal", 0},
    {NativeLineScaleMode, "VERTICAL", "vertical", 0},
    {NativeStageAlign, "BOTTOM", "B", 0},
    {NativeStageAlign, "BOTTOM_LEFT", "BL", 0},
    {NativeStageAlign, "BOTTOM_RIGHT", "BR", 0},
    {NativeStageAlign, "LEFT", "L", 0},
    {NativeStageAlign, "RIGHT", "R", 0},
    {NativeStageAlign, "TOP", "T", 0},
    {NativeStageAlign, "TOP_LEFT", "TL", 0},
    {NativeStageAlign, "TOP_RIGHT", "TR", 0},
    {NativeStageDisplayState, "NORMAL", "normal", 0},
    {NativeStageDisplayState, "FULL_SCREEN", "fullScreen", 0},
    {NativeStageQuality, "LOW", "low", 0},
    {NativeStageQuality, "MEDIUM", "medium", 0},
    {NativeStageQuality, "HIGH", "high", 0},
    {NativeStageQuality, "BEST", "best", 0},
    {NativeStageScaleMode, "EXACT_FIT", "exactFit", 0},
    {NativeStageScaleMode, "NO_BORDER", "noBorder", 0},
    {NativeStageScaleMode, "NO_SCALE", "noScale", 0},
    {NativeStageScaleMode, "SHOW_ALL", "showAll", 0},
    {NativeSWFVersion, "FLASH1", 0, 1},
    {NativeSWFVersion, "FLASH2", 0, 2},
    {NativeSWFVersion, "FLASH3", 0, 3},
    {NativeSWFVersion, "FLASH4", 0, 4},
    {NativeSWFVersion, "FLASH5", 0, 5},
    {NativeSWFVersion, "FLASH6", 0, 6},
    {NativeSWFVersion, "FLASH7", 0, 7},
    {NativeSWFVersion, "FLASH8", 0, 8},
    {NativeSWFVersion, "FLASH9", 0, 9},
    {NativeURLLoaderDataFormat, "TEXT", "text", 0},
    {NativeURLLoaderDataFormat, "BINARY", "binary", 0},
    {NativeURLLoaderDataFormat, "VARIABLES", "variables", 0},
    {NativeURLRequestMethod, "POST", "POST", 0},
    {NativeURLRequestMethod, "GET", "GET", 0},
    {NativeSharedObjectFlushStatus, "FLUSHED", "flushed", 0},
    {NativeSharedObjectFlushStatus, "PENDING", "pending", 0},
    {NativeIMEConversionMode, "ALPHANUMERIC_FULL", "ALPHANUMERIC_FULL", 0},
    {NativeIMEConversionMode, "ALPHANUMERIC_HALF", "ALPHANUMERIC_HALF", 0},
    {NativeIMEConversionMode, "CHINESE", "CHINESE", 0},
    {NativeIMEConversionMode, "JAPANESE_HIRAGANA", "JAPANESE_HIRAGANA", 0},
    {NativeIMEConversionMode, "JAPANESE_KATAKANA_FULL", "JAPANESE_KATAKANA_FULL", 0},
    {NativeIMEConversionMode, "JAPANESE_KATAKANA_HALF", "JAPANESE_KATAKANA_HALF", 0},
    {NativeIMEConversionMode, "KOREAN", "KOREAN", 0},
    {NativeIMEConversionMode, "UNKNOWN", "UNKNOWN", 0},
    {NativeSecurityPanel, "DEFAULT", "default", 0},
    {NativeSecurityPanel, "PRIVACY", "privacy", 0},
    {NativeSecurityPanel, "LOCAL_STORAGE", "localStorage", 0},
    {NativeSecurityPanel, "MICROPHONE", "microphone", 0},
    {NativeSecurityPanel, "CAMERA", "camera", 0},
    {NativeSecurityPanel, "DISPLAY", "display", 0},
    {NativeSecurityPanel, "SETTINGS_MANAGER", "settingsManager", 0},
    {NativeAntiAliasType, "NORMAL", "normal", 0},
    {NativeAntiAliasType, "ADVANCED", "advanced", 0},
    {NativeGridFitType, "NONE", "none", 0},
    {NativeGridFitType, "PIXEL", "pixel", 0},
    {NativeGridFitType, "SUBPIXEL", "subpixel", 0},
    {NativeTextColorType, "DARK_COLOR", "dark", 0},
    {NativeTextColorType, "LIGHT_COLOR", "light", 0},
    {NativeTextDisplayMode, "LCD", "lcd", 0},
    {NativeTextDisplayMode, "CRT", "crt", 0},
    {NativeTextDisplayMode, "DEFAULT", "default", 0},
    {NativeTextFormatDisplay, "INLINE", "inline", 0},
    {NativeTextFormatDisplay, "BLOCK", "block", 0},
    {NativeKeyLocation, "STANDARD", 0, 0},
    {NativeKeyLocation, "LEFT", 0, 1},
    {NativeKeyLocation, "RIGHT", 0, 2},
    {NativeKeyLocation, "NUM_PAD", 0, 3},
    {NativeXMLNodeType, "ELEMENT_NODE", 0, 1},
    {NativeXMLNodeType, "TEXT_NODE", 0, 3},
    {NativeXMLNodeType, "CDATA_NODE", 0, 4},
    {NativeXMLNodeType, "PROCESSING_INSTRUCTION_NODE", 0, 7},
    {NativeXMLNodeType, "COMMENT_NODE", 0, 8},
    {NativeXMLNodeType, "DOCUMENT_TYPE_NODE", 0, 10},
    {NativeXMLNodeType, "XML_DECLARATION", 0, 13},
    {NativePrintJobOrientation, "LANDSCAPE", "landscape", 0},
    {NativePrintJobOrientation, "PORTRAIT", "portrait", 0},
    {NativeOrientation3D, "EULER_ANGLES", "eulerAngles", 0},
    {NativeOrientation3D, "AXIS_ANGLE", "axisAngle", 0},
    {NativeOrientation3D, "QUATERNION", "quaternion", 0},
    /* EN: Share numeric path selectors with the C ABI, not a second table.
     * RU: Общие численные селекторы пути из C ABI, без второй таблицы. */
    {NativeGraphicsPathCommand, "NO_OP", 0, FVM_GRAPHICS_PATH_NO_OP},
    {NativeGraphicsPathCommand, "MOVE_TO", 0, FVM_GRAPHICS_PATH_MOVE_TO},
    {NativeGraphicsPathCommand, "LINE_TO", 0, FVM_GRAPHICS_PATH_LINE_TO},
    {NativeGraphicsPathCommand, "CURVE_TO", 0, FVM_GRAPHICS_PATH_CURVE_TO},
    {NativeGraphicsPathCommand, "WIDE_MOVE_TO", 0, FVM_GRAPHICS_PATH_WIDE_MOVE_TO},
    {NativeGraphicsPathCommand, "WIDE_LINE_TO", 0, FVM_GRAPHICS_PATH_WIDE_LINE_TO},
    {NativeGraphicsPathWinding, "EVEN_ODD", "evenOdd", 0},
    {NativeGraphicsPathWinding, "NON_ZERO", "nonZero", 0},
    {NativeTriangleCulling, "NONE", "none", 0},
    {NativeTriangleCulling, "POSITIVE", "positive", 0},
    {NativeTriangleCulling, "NEGATIVE", "negative", 0},
};

/* EN: SWF 10 constants only. Keep later LineJustification members out of this profile.
 * RU: Константы SWF 10. Более поздние поля LineJustification сюда не входят. */
const OptionConstant EngineConstants[] = {
    {NativeBreakOpportunity, "ALL", "all", 0},
    {NativeBreakOpportunity, "ANY", "any", 0},
    {NativeBreakOpportunity, "AUTO", "auto", 0},
    {NativeBreakOpportunity, "NONE", "none", 0},
    {NativeCFFHinting, "HORIZONTAL_STEM", "horizontalStem", 0},
    {NativeCFFHinting, "NONE", "none", 0},
    {NativeDigitCase, "DEFAULT", "default", 0},
    {NativeDigitCase, "LINING", "lining", 0},
    {NativeDigitCase, "OLD_STYLE", "oldStyle", 0},
    {NativeDigitWidth, "DEFAULT", "default", 0},
    {NativeDigitWidth, "PROPORTIONAL", "proportional", 0},
    {NativeDigitWidth, "TABULAR", "tabular", 0},
    {NativeFontLookup, "DEVICE", "device", 0},
    {NativeFontLookup, "EMBEDDED_CFF", "embeddedCFF", 0},
    {NativeFontPosture, "ITALIC", "italic", 0},
    {NativeFontPosture, "NORMAL", "normal", 0},
    {NativeFontWeight, "BOLD", "bold", 0},
    {NativeFontWeight, "NORMAL", "normal", 0},
    {NativeJustificationStyle, "PRIORITIZE_LEAST_ADJUSTMENT", "prioritizeLeastAdjustment", 0},
    {NativeJustificationStyle, "PUSH_IN_KINSOKU", "pushInKinsoku", 0},
    {NativeJustificationStyle, "PUSH_OUT_ONLY", "pushOutOnly", 0},
    {NativeKerning, "AUTO", "auto", 0},
    {NativeKerning, "OFF", "off", 0},
    {NativeKerning, "ON", "on", 0},
    {NativeLigatureLevel, "COMMON", "common", 0},
    {NativeLigatureLevel, "EXOTIC", "exotic", 0},
    {NativeLigatureLevel, "MINIMUM", "minimum", 0},
    {NativeLigatureLevel, "NONE", "none", 0},
    {NativeLigatureLevel, "UNCOMMON", "uncommon", 0},
    {NativeLineJustification, "ALL_BUT_LAST", "allButLast", 0},
    {NativeLineJustification, "ALL_INCLUDING_LAST", "allIncludingLast", 0},
    {NativeLineJustification, "UNJUSTIFIED", "unjustified", 0},
    {NativeRenderingMode, "CFF", "cff", 0},
    {NativeRenderingMode, "NORMAL", "normal", 0},
    {NativeTabAlignment, "CENTER", "center", 0},
    {NativeTabAlignment, "DECIMAL", "decimal", 0},
    {NativeTabAlignment, "END", "end", 0},
    {NativeTabAlignment, "START", "start", 0},
    {NativeTextBaseline, "ASCENT", "ascent", 0},
    {NativeTextBaseline, "DESCENT", "descent", 0},
    {NativeTextBaseline, "IDEOGRAPHIC_BOTTOM", "ideographicBottom", 0},
    {NativeTextBaseline, "IDEOGRAPHIC_CENTER", "ideographicCenter", 0},
    {NativeTextBaseline, "IDEOGRAPHIC_TOP", "ideographicTop", 0},
    {NativeTextBaseline, "ROMAN", "roman", 0},
    {NativeTextBaseline, "USE_DOMINANT_BASELINE", "useDominantBaseline", 0},
    {NativeTextLineCreationResult, "COMPLETE", "complete", 0},
    {NativeTextLineCreationResult, "EMERGENCY", "emergency", 0},
    {NativeTextLineCreationResult, "INSUFFICIENT_WIDTH", "insufficientWidth", 0},
    {NativeTextLineCreationResult, "SUCCESS", "success", 0},
    {NativeTextLineValidity, "INVALID", "invalid", 0},
    {NativeTextLineValidity, "POSSIBLY_INVALID", "possiblyInvalid", 0},
    {NativeTextLineValidity, "STATIC", "static", 0},
    {NativeTextLineValidity, "VALID", "valid", 0},
    {NativeTextRotation, "AUTO", "auto", 0},
    {NativeTextRotation, "ROTATE_0", "rotate0", 0},
    {NativeTextRotation, "ROTATE_180", "rotate180", 0},
    {NativeTextRotation, "ROTATE_270", "rotate270", 0},
    {NativeTextRotation, "ROTATE_90", "rotate90", 0},
    {NativeTypographicCase, "CAPS", "caps", 0},
    {NativeTypographicCase, "CAPS_AND_SMALL_CAPS", "capsAndSmallCaps", 0},
    {NativeTypographicCase, "DEFAULT", "default", 0},
    {NativeTypographicCase, "LOWERCASE", "lowercase", 0},
    {NativeTypographicCase, "SMALL_CAPS", "smallCaps", 0},
    {NativeTypographicCase, "TITLE", "title", 0},
    {NativeTypographicCase, "UPPERCASE", "uppercase", 0},
};
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
GlobalNative option_class_id(const FVM_Value &name, unsigned int packages)
{
    if ((packages & PermissionsPackage) && core_name(name, "PermissionStatus"))
    {
        return NativePermissionStatus;
    }
    if ((packages & UtilsPackage) && core_name(name, "CompressionAlgorithm"))
    {
        return NativeCompressionAlgorithm;
    }
    if ((packages & MediaPackage) && core_name(name, "StageVideoAvailability"))
    {
        return NativeStageVideoAvailability;
    }
    if (packages & TextEnginePackage)
    {
        for (size_t i = 0; i < sizeof(EngineNames) / sizeof(*EngineNames); ++i)
        {
            if (core_name(name, EngineNames[i].qualified + sizeof("flash.text.engine::") - 1))
            {
                return static_cast<GlobalNative>(NativeBreakOpportunity + i);
            }
        }
    }
    if (packages & DisplayPackage)
    {
        if (core_name(name, "GraphicsPathCommand"))
        {
            return NativeGraphicsPathCommand;
        }
        if (core_name(name, "GraphicsPathWinding"))
        {
            return NativeGraphicsPathWinding;
        }
        if (core_name(name, "TriangleCulling"))
        {
            return NativeTriangleCulling;
        }
    }
    if ((packages & GeomPackage) && core_name(name, "Orientation3D"))
    {
        return NativeOrientation3D;
    }
    if (!(packages & (DisplayPackage | NetPackage | SystemPackage | TextPackage | UiPackage | XmlPackage | PrintingPackage)))
    {
        return NoNative;
    }
    for (size_t i = 0; i < sizeof(Classes) / sizeof(*Classes); ++i)
    {
        const OptionClass &entry = Classes[i];
        if ((packages & entry.package) && core_name(name, std::strchr(entry.qualified, ':') + 2))
        {
            return static_cast<GlobalNative>(NativeActionScriptVersion + i);
        }
    }
    return NoNative;
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
const char *option_class_name(GlobalNative id)
{
    if (text_engine_option_class(id))
    {
        return EngineNames[id - NativeBreakOpportunity].qualified;
    }
    switch (id)
    {
    case NativePermissionStatus:
        return "flash.permissions::PermissionStatus";
    case NativeCompressionAlgorithm:
        return "flash.utils::CompressionAlgorithm";
    case NativeStageVideoAvailability:
        return "flash.media::StageVideoAvailability";
    case NativeOrientation3D:
        return "flash.geom::Orientation3D";
    case NativeGraphicsPathCommand:
        return "flash.display::GraphicsPathCommand";
    case NativeGraphicsPathWinding:
        return "flash.display::GraphicsPathWinding";
    case NativeTriangleCulling:
        return "flash.display::TriangleCulling";
    default:
        break;
    }
    return id >= NativeActionScriptVersion && id <= NativePrintJobOrientation ?
        Classes[id - NativeActionScriptVersion].qualified : 0;
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
bool option_constructor_class(GlobalNative id)
{
    return option_class_name(id) || option_reference_type(id) != AnyType ||
        text_option_class(id) || filter_option_class(id) ||
        id == NativeEventPhase || id == NativeEndian || id == NativeTextRenderer;
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
Type option_reference_type(GlobalNative id)
{
    if (id >= NativeActionScriptVersion && id <= NativeSharedObjectFlushStatus)
    {
        return static_cast<Type>(ActionScriptVersionType + id - NativeActionScriptVersion);
    }
    switch (id)
    {
    case NativePermissionStatus:
        return PermissionStatusType;
    case NativeStageVideoAvailability:
        return StageVideoAvailabilityType;
    case NativeGradientType:
        return GradientTypeType;
    case NativeInterpolationMethod:
        return InterpolationMethodType;
    case NativeSpreadMethod:
        return SpreadMethodType;
    case NativePixelSnapping:
        return PixelSnappingType;
    case NativeObjectEncoding:
        return ObjectEncodingType;
    default:
        return AnyType;
    }
}


/* [GC:] EN/RU: See display_options.hpp. / См. display_options.hpp. */
FVM_Result construct_option(Script &script, const FVM_Value &klass, GlobalNative id, size_t count, FVM_Value &out)
{
    if (count)
    {
        return raise_error(script.context, NativeArgumentError, "Option class takes no constructor arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value key, prototype;
    fvm_value_string(&key, "prototype");
    FVM_Result result = read_native_prototype(script, klass, key, prototype);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope retained(script.context, prototype.object);
        result = new_library_value(script.context, id, out);
        if (result == FVM_OK)
        {
            out.object->prototype = prototype.object;
        }
    }
    return result;
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
bool text_engine_option_value(GlobalNative id, const FVM_Value &value)
{
    for (size_t i = 0; i < sizeof(EngineConstants) / sizeof(*EngineConstants); ++i)
    {
        const OptionConstant &member = EngineConstants[i];
        if (member.owner == id && core_name(value, member.value))
        {
            return true;
        }
    }
    return false;
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
FVM_Result read_option_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out, FVM_AVM2ApiProfile level)
{
    if (id == NativeCompressionAlgorithm)
    {
        return read_compression_constant(key, out, level);
    }
    /* EN: New selector on a class already available in FP10.
     * RU: Новый селектор в классе, уже доступном в FP10. */
    if (id == NativeGraphicsPathCommand && core_name(key, "CUBIC_CURVE_TO"))
    {
        if (level < FVM_AVM2_API_FP11_0)
        {
            return FVM_NOT_FOUND;
        }
        fvm_value_number(&out, FVM_GRAPHICS_PATH_CUBIC_CURVE_TO);
        return FVM_OK;
    }
    const bool engine = text_engine_option_class(id);
    const OptionConstant *entries = engine ? EngineConstants : Constants;
    const size_t count = engine ? sizeof(EngineConstants) / sizeof(*EngineConstants) :
        sizeof(Constants) / sizeof(*Constants);
    for (size_t i = 0; i < count; ++i)
    {
        const OptionConstant &member = entries[i];
        if (member.owner == id && core_name(key, member.name))
        {
            const char *value = id == NativeBlendMode ? fvm_movieclip_blend_name(member.number) : member.value;
            if (value)
            {
                return fvm_value_string(&out, value);
            }
            fvm_value_number(&out, member.number);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}
}
