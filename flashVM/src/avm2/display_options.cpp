/* Copyright (c) 2026 bhgv
 * EN: Share option class identities among ABC, reflection and property access.
 * RU: Использовать общие классы параметров в ABC, рефлексии и доступе к свойствам.
 */
#include "display_options.hpp"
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
}; /* Player 9 options and SWF 10 geometry/graphics selectors. */
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
GlobalNative option_class_id(const FVM_Value &name, unsigned int packages)
{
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
    switch (id)
    {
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
FVM_Result read_option_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out)
{
    for (size_t i = 0; i < sizeof(Constants) / sizeof(*Constants); ++i)
    {
        const OptionConstant &member = Constants[i];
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
