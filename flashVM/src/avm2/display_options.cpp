/* Copyright (c) 2026 bhgv
 * EN: Share display option identities among ABC, reflection and property access.
 * RU: Использовать общие классы параметров сцены в ABC, рефлексии и доступе к свойствам.
 */
#include "display_options.hpp"
#include "core_members.hpp"
#include "../standard/movieclip_effects.hpp"
#include "../render/display_effects.hpp"

namespace fvm_avm2
{
namespace
{
const char *const Classes[] = {
    "flash.display::ActionScriptVersion",
    "flash.display::BitmapDataChannel",
    "flash.display::BlendMode",
    "flash.display::CapsStyle",
    "flash.display::JointStyle",
    "flash.display::LineScaleMode",
    "flash.display::StageAlign",
    "flash.display::StageDisplayState",
    "flash.display::StageQuality",
    "flash.display::StageScaleMode"
}; /* GlobalNative order, starting at NativeActionScriptVersion. */


/* EN: Bind the public constant to its exact AS3 spelling or native blend selector.
 * RU: Сопоставить публичную константу с точным значением AS3 или нативным режимом смешивания. */
struct DisplayConstant
{
    GlobalNative owner; /* Declaring class. */
    const char *name;   /* Counted lookup key. */
    const char *value;  /* String payload, or null for a selector. */
    unsigned number;    /* Numeric payload or native blend selector. */
};

const DisplayConstant Constants[] = {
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
    {NativeStageScaleMode, "SHOW_ALL", "showAll", 0}
}; /* Flash Player 9 members, including the 9.0.28 full-screen constant. */
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
GlobalNative display_option_id(const FVM_Value &name)
{
    const size_t prefix = sizeof("flash.display::") - 1;
    for (size_t i = 0; i < sizeof(Classes) / sizeof(*Classes); ++i)
    {
        if (core_name(name, Classes[i] + prefix))
        {
            return static_cast<GlobalNative>(NativeActionScriptVersion + i);
        }
    }
    return NoNative;
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
const char *display_option_name(GlobalNative id)
{
    return id >= NativeActionScriptVersion && id <= NativeStageScaleMode ?
        Classes[id - NativeActionScriptVersion] : 0;
}


/* EN/RU: See display_options.hpp. / См. display_options.hpp. */
FVM_Result read_display_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out)
{
    for (size_t i = 0; i < sizeof(Constants) / sizeof(*Constants); ++i)
    {
        const DisplayConstant &member = Constants[i];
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
