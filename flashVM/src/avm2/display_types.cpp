/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain native AS3 scene roles and drawable owner identities.
 * RU: Удерживать нативные роли AS3 и владельцев контуров.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "instance.hpp"
#include "../avm1/display_property_ids.h"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_construction.hpp"
#include "../standard/movieclip_button.hpp"
#include "../standard/movieclip_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/movieclip_video.hpp"
#include "../standard/text_edit.hpp"
#include <climits>
#include <cstdio>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char DisplayRole[] = "__avm2_display_role"; /* Private native display flavor. */
const char DisplayPen[] = "__avm2_graphics";      /* Managed cached pen retained by this native node. */


/* EN: Identify a native display flavor; unknown static art remains a leaf.
 * RU: Определить нативный тип узла, неизвестная статическая графика остаётся листом. */
GlobalNative role(FVM_Object *clip)
{
    FVM_Object *data = 0;
    if (state(clip, data) != FVM_OK)
    {
        return NoNative;
    }
    if (clip->resource_kind == FVM_RESOURCE_AVM2_STAGE)
    {
        return NativeStage;
    }
    FVM_Value value;
    if (field(data, DisplayRole, value) == FVM_OK)
    {
        return static_cast<GlobalNative>(static_cast<int>(value.number));
    }
    if (loader_info(clip))
    {
        return NativeLoader;
    }
    if (fvm_movieclip_text_field(clip))
    {
        return NativeTextField;
    }
    if (fvm_movieclip_is_as3_button(clip))
    {
        return NativeSimpleButton;
    }
    FVM_Object *symbol = 0;
    if (private_object(data, "scene_symbol", symbol) == FVM_OK)
    {
        if (fvm_video_symbol(symbol))
        {
            return NativeVideo;
        }
        if (symbol->properties.find("static_text") != symbol->properties.end())
        {
            return NativeStaticText;
        }
        if (symbol->properties.find("morph_end_paths") != symbol->properties.end())
        {
            return NativeMorphShape;
        }
    }
    if (data->properties.find("static_art") != data->properties.end())
    {
        return NativeDisplayObject;
    }
    return NativeMovieClip;
}
}


/* EN/RU: See graphics.hpp. / См. graphics.hpp. */
GlobalNative display_role(FVM_Object *clip)
{
    return role(clip);
}


/* EN/RU: See graphics.hpp. / См. graphics.hpp. */
void mark_display(FVM_Object *clip, GlobalNative id)
{
    FVM_Object *data = 0;
    if (state(clip, data) == FVM_OK)
    {
        data->properties[DisplayRole] = number(id);
    }
}


/* EN/RU: See graphics.hpp. / См. graphics.hpp. */
bool display_matches(FVM_Object *clip, Type type)
{
    const GlobalNative id = role(clip);
    switch (type)
    {
    case ShapeType:
        return id == NativeShape;
    case TextLineType:
        return id == NativeTextLine;
    case BitmapType:
        return id == NativeBitmap;
    case TextFieldType:
        return id == NativeTextField;
    case SpriteType:
        return id == NativeSprite || id == NativeMovieClip;
    case MovieClipType:
        return id == NativeMovieClip;
    case SimpleButtonType:
        return id == NativeSimpleButton;
    case DisplayContainerType:
        return id == NativeSprite || id == NativeMovieClip || id == NativeLoader || id == NativeStage ||
            id == NativeTextLine;
    case InteractiveObjectType:
        return id == NativeSprite || id == NativeMovieClip || id == NativeLoader ||
            id == NativeStage || id == NativeTextField || id == NativeTextLine || fvm_movieclip_is_button(clip);
    default:
        return false;
    }
}


/* [GC:] EN: Assign a fresh default name to the rooted script-created display object.
 * RU: Присвоить новое имя по умолчанию удерживаемому объекту, созданному скриптом. */
static FVM_Result name_script_display(FVM_Object &clip)
{
    FVM_Context *context = clip.owner;
    if (context->avm2_display_sequence == ULONG_MAX)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const unsigned long serial = context->avm2_display_sequence + 1;
    char name[sizeof("instance") + CHAR_BIT * sizeof(serial)];
    std::sprintf(name, "instance%lu", serial);
    FVM_Value value;
    fvm_value_string(&value, name);
    FVM_Result result = fvm_native_result(context, FVM_OK, &value);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_set_action_property(context, &clip, FVM_AVM1_PROPERTY_NAME, value);
    }
    if (result == FVM_OK)
    {
        context->avm2_display_sequence = serial;
    }
    return result;
}


/* [GC:] EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result construct_display(Script &script, GlobalNative id, size_t count, FVM_Value &out)
{
    if (count)
    {
        return raise_error(script.context, NativeArgumentError, "Display constructor takes no arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    return create_native_display(script.context, script.movie.library, id, out);
}


/* [GC:] EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result create_native_display(FVM_Context *context, FVM_Object *library, GlobalNative id, FVM_Value &out)
{
    FVM_Object *clip = 0;
    const FVM_Result status = fvm_movieclip_create_symbol(context, library, 0, &clip);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope retained(context, clip);
    const FVM_Result named = name_script_display(*clip);
    if (named == FVM_OK)
    {
        mark_display(clip, id);
        out = object(clip);
    }
    return named;
}


/* [GC:] EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result display_graphics(FVM_Object *clip, FVM_Value &out)
{
    const GlobalNative id = role(clip);
    if (id != NativeShape && id != NativeSprite && id != NativeMovieClip)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *data = clip->resource_result.object;
    FVM_Object *pen = 0;
    if (private_object(data, DisplayPen, pen) != FVM_OK)
    {
        FVM_Context *context = clip->owner;
        FVM_ObjectRootScope retained(context, clip);
        const FVM_Result status = fvm_object_create(context, &pen);
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_ObjectRootScope retained_pen(context, pen);
        pen->resource_kind = FVM_RESOURCE_AVM2_GRAPHICS;
        pen->resource_result_valid = true;
        pen->resource_result = object(clip);
        data->properties[DisplayPen] = object(pen);
    }
    out = object(pen);
    return FVM_OK;
}


/* EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Object *cached_display_graphics(Script &script, const FVM_Value &receiver)
{
    FVM_Object *clip = receiver.type == FVM_VALUE_OBJECT ? receiver.object : 0;
    if (!clip || clip->owner != script.context || receiver.metatable || script.owns(receiver) ||
        !loader_instance(script.context, DisplayObjectType, receiver) || instance_domain(script.context, receiver))
    {
        return 0;
    }
    const GlobalNative id = role(clip);
    if (id != NativeShape && id != NativeSprite && id != NativeMovieClip)
    {
        return 0;
    }
    FVM_Object *pen = 0;
    if (private_object(clip->resource_result.object, DisplayPen, pen) != FVM_OK || !pen ||
        pen->owner != script.context || pen->resource_kind != FVM_RESOURCE_AVM2_GRAPHICS ||
        !pen->resource_result_valid || pen->resource_result.object != clip)
    {
        return 0;
    }
    return clip;
}


/* EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Object *graphics_owner(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *pen = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    return pen && pen->owner == context && pen->resource_kind == FVM_RESOURCE_AVM2_GRAPHICS ?
        pen->resource_result.object : 0;
}
}
