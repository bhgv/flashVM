/* Copyright (c) 2026 bhgv
 * [GC:] EN: Route typed SimpleButton state operands to native display ownership.
 * RU: Передавать типизированные состояния SimpleButton нативному дереву сцены.
 */
#include "simple_button.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_button.hpp"
#include "../standard/movieclip_button_states.hpp"
#include "../standard/movieclip_construction.hpp"
#include "../standard/movieclip_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../swf/button_constants.h"
#include "flashvm/property.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Coerce one borrowed button state, excluding Stage and cyclic native geometry.
 * RU: Привести одно состояние кнопки, исключая Stage и циклы нативной геометрии. */
FVM_Result state_object(FVM_Object &clip, FVM_Value value, FVM_Object *&out)
{
    const FVM_Result result = coerce(clip.owner, value, DisplayObjectType);
    if (result != FVM_OK)
    {
        return result;
    }
    out = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    FVM_Object *data = 0;
    if (out && (state(out, data) != FVM_OK || out->resource_kind == FVM_RESOURCE_AVM2_STAGE ||
        out == clip.owner->swf_root || fvm_movieclip_is_class_prototype(out)))
    {
        return raise_error(clip.owner, NativeArgumentError, "Invalid button state display object", FVM_AVM2_DISPLAY_CYCLE);
    }
    unsigned int distance = 0;
    for (FVM_Object *node = &clip; out && node; node = parent(node))
    {
        if (node == out || distance++ >= FVM_MOVIECLIP_QUERY_MAX_DEPTH)
        {
            return raise_error(clip.owner, NativeArgumentError, "Button state creates a display cycle", FVM_AVM2_DISPLAY_CYCLE);
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See simple_button.hpp. / См. simple_button.hpp. */
FVM_Result construct_button(Script &script, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Object *clip = 0;
    FVM_Result result = fvm_movieclip_create_symbol(script.context, script.movie.library, 0, &clip);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope retained(script.context, clip);
        result = initialize_button(*clip, count, args);
        if (result == FVM_OK)
        {
            out = object(clip);
        }
    }
    return result;
}


/* [GC:] EN/RU: See simple_button.hpp. / См. simple_button.hpp. */
FVM_Result initialize_button(FVM_Object &clip, size_t count, const FVM_Value *args)
{
    if (fvm_movieclip_is_as3_button(&clip))
    {
        /* A linked constructor without arguments keeps the authored button definition. */
        return count == 0 ? FVM_OK : FVM_UNSUPPORTED;
    }
    FVM_Object *items[FVM_BUTTON_HIT_FRAME] = {0};
    if (count > sizeof(items) / sizeof(*items))
    {
        return raise_error(clip.owner, NativeArgumentError, "SimpleButton expects up to four states",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result result = state_object(clip, args[i], items[i]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return fvm_button_init_states(clip, items);
}


/* EN/RU: See simple_button.hpp. / См. simple_button.hpp. */
unsigned int button_state_property(FVM_Object *clip, const FVM_Value &name)
{
    if (clip && !fvm_movieclip_is_as3_button(clip))
    {
        return 0;
    }
    const char *names[] = {"upState", "overState", "downState", "hitTestState"};
    for (unsigned int slot = FVM_BUTTON_UP_FRAME; slot <= FVM_BUTTON_HIT_FRAME; ++slot)
    {
        if (core_name(name, names[slot - FVM_BUTTON_UP_FRAME]))
        {
            return slot;
        }
    }
    return 0;
}


/* [GC:] EN/RU: See simple_button.hpp. / См. simple_button.hpp. */
FVM_Result read_button_state(FVM_Object &clip, unsigned int slot, FVM_Value &out)
{
    const FVM_Result result = fvm_movieclip_prepare_button_states(clip);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_Object *states = fvm_button_states(&clip);
    const Slots::const_iterator value = states->indexed.find(slot);
    out = value != states->indexed.end() ? value->second : object(0);
    return FVM_OK;
}


/* [GC:] EN/RU: See simple_button.hpp. / См. simple_button.hpp. */
FVM_Result write_button_state(FVM_Object &clip, unsigned int slot, FVM_Value value)
{
    FVM_Object *child = 0;
    FVM_Result result = state_object(clip, value, child);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_prepare_button_states(clip);
    }
    return result == FVM_OK ? fvm_button_write_state(clip, slot, child) : result;
}


/* EN/RU: See simple_button.hpp. / См. simple_button.hpp. */
bool tracks_menu(FVM_Object *clip)
{
    FVM_Value flag;
    return (fvm_movieclip_is_as3_button(clip) || display_matches(clip, MovieClipType)) &&
        field(clip, "trackAsMenu", flag) == FVM_OK &&
        flag.type == FVM_VALUE_BOOLEAN && flag.boolean;
}


/* [GC:] EN/RU: See simple_button.hpp. / См. simple_button.hpp. */
FVM_Result write_menu_tracking(FVM_Object &clip, FVM_Value value)
{
    const FVM_Result result = coerce(clip.owner, value, BooleanType);
    return result == FVM_OK ? fvm_object_set(clip.owner, &clip, "trackAsMenu", &value) : result;
}
}
