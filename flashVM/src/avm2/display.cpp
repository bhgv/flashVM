/* Copyright (c) 2026 bhgv
 * EN: Expose selected AS3 display scalars on the existing root clip.
 * RU: Предоставить поддерживаемые свойства AS3 у существующего корневого клипа.
 */
#include "host_bindings.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../avm1/display_property_ids.h"
#include "../standard/movieclip_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/movieclip_scene.hpp"
#include "../core/execution_work_scope.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* EN: Match counted public display names. Only MovieClip exposes timeline fields.
 * RU: Сопоставить публичные свойства с длинами. Поля шкалы доступны у MovieClip. */
unsigned int display_property(const FVM_Value &name, bool movieclip)
{
    struct Member
    {
        const char *name;  /* Public AS3 property name. */
        unsigned int id;   /* Existing native clip storage property. */
        bool timeline;     /* Requires a MovieClip display base. */
    };
    const Member members[] = {
        {"x", FVM_AVM1_PROPERTY_X, false},
        {"y", FVM_AVM1_PROPERTY_Y, false},
        {"rotation", FVM_AVM1_PROPERTY_ROTATION, false},
        {"currentFrame", FVM_AVM1_PROPERTY_CURRENT_FRAME, true},
        {"totalFrames", FVM_AVM1_PROPERTY_TOTAL_FRAMES, true}
    };
    if (name.type == FVM_VALUE_STRING)
    {
        const size_t length = fvm_value_string_size(&name);
        for (size_t i = 0; i < sizeof(members) / sizeof(members[0]); ++i)
        {
            if ((!members[i].timeline || movieclip) && length == std::strlen(members[i].name) &&
                std::memcmp(name.string, members[i].name, length) == 0)
            {
                return members[i].id;
            }
        }
    }
    return FVM_AVM1_PROPERTY_COUNT;
}
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool has_display_property(const FVM_Value &name, bool movieclip)
{
    return load_name(name, "parent") || load_name(name, "numChildren") || load_name(name, "loaderInfo") ||
        display_property(name, movieclip) != FVM_AVM1_PROPERTY_COUNT;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result get_display_property(FVM_Context *context, FVM_Object *clip, const FVM_Value &name, bool movieclip,
                                 FVM_Value &out)
{
    if (load_name(name, "parent"))
    {
        out = fvm_movieclip_storage::object(fvm_movieclip_storage::parent(clip));
        return FVM_OK;
    }
    if (load_name(name, "numChildren"))
    {
        FVM_Object *children = 0;
        const FVM_Result result = fvm_movieclip_scene_children(clip, &children);
        if (result == FVM_OK)
        {
            fvm_value_number(&out, static_cast<double>(children->indexed.size()));
        }
        return result;
    }
    const unsigned int id = display_property(name, movieclip);
    if (id == FVM_AVM1_PROPERTY_COUNT)
    {
        return FVM_UNSUPPORTED;
    }
    return fvm_movieclip_get_action_property(context, clip, id, &out);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result set_display_property(FVM_Context *context, FVM_Object *clip, const FVM_Value &name, bool movieclip,
                                 const FVM_Value &value)
{
    const unsigned int id = display_property(name, movieclip);
    if (id == FVM_AVM1_PROPERTY_COUNT || id == FVM_AVM1_PROPERTY_CURRENT_FRAME ||
        id == FVM_AVM1_PROPERTY_TOTAL_FRAMES)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value number = value;
    const FVM_Result result = coerce(context, number, NumberType);
    return result == FVM_OK ? fvm_movieclip_set_action_property(context, clip, id, number) : result;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool has_display_method(const FVM_Value &name)
{
    return load_name(name, "getChildByName") || load_name(name, "addChild") || load_name(name, "removeChild");
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result call_display(FVM_Object *clip, const FVM_Value &name, size_t count, const FVM_Value *args,
                        FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    using namespace fvm_movieclip_storage;
    const bool add = load_name(name, "addChild");
    if (add || load_name(name, "removeChild"))
    {
        FVM_Context *context = clip->owner;
        if (loader_info(clip) || count != 1 || !loader_instance(context, DisplayObjectType, args[0]))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *child = args[0].object;
        const FVM_Result result = add ? fvm_movieclip_scene_add(context, clip, child) :
            parent(child) == clip ? fvm_movieclip_scene_remove(context, child) : FVM_NOT_FOUND;
        if (result == FVM_OK)
        {
            out = args[0];
        }
        return result;
    }
    if (!load_name(name, "getChildByName"))
    {
        return FVM_UNSUPPORTED;
    }
    if (count != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    FVM_Object *children = 0;
    FVM_Result result = fvm_movieclip_scene_children(clip, &children);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t length = fvm_value_string_size(args);
    FVM_Object *selected = 0;
    unsigned long depth = 0;
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (selected && i->first >= depth)
        {
            continue;
        }
        FVM_Value child;
        if (i->second.type == FVM_VALUE_OBJECT && i->second.object &&
            field(i->second.object, "_name", child) == FVM_OK && child.type == FVM_VALUE_STRING &&
            fvm_value_string_size(&child) == length && !std::memcmp(child.string, args[0].string, length))
        {
            selected = i->second.object;
            depth = i->first;
        }
    }
    out = object(selected);
    return FVM_OK;
}
}
