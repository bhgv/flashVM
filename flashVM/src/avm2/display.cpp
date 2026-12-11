/* Copyright (c) 2026 bhgv
 * EN: Expose selected AS3 display scalars on the existing root clip.
 * RU: Предоставить поддерживаемые свойства AS3 у существующего корневого клипа.
 */
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "graphics.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../avm1/display_property_ids.h"
#include "../standard/movieclip_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/movieclip_scene.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/depth_order.hpp"
#include "../core/object_root_scope.hpp"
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
        {"scaleX", FVM_AVM1_PROPERTY_XSCALE, false},
        {"scaleY", FVM_AVM1_PROPERTY_YSCALE, false},
        {"alpha", FVM_AVM1_PROPERTY_ALPHA, false},
        {"visible", FVM_AVM1_PROPERTY_VISIBLE, false},
        {"width", FVM_AVM1_PROPERTY_WIDTH, false},
        {"height", FVM_AVM1_PROPERTY_HEIGHT, false},
        {"name", FVM_AVM1_PROPERTY_NAME, false},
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
        load_name(name, "graphics") ||
        display_property(name, movieclip) != FVM_AVM1_PROPERTY_COUNT;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result get_display_property(FVM_Context *context, FVM_Object *clip, const FVM_Value &name, bool movieclip,
                                 FVM_Value &out)
{
    if (load_name(name, "graphics"))
    {
        return display_graphics(clip, out);
    }
    if (load_name(name, "parent"))
    {
        out = fvm_movieclip_storage::object(fvm_movieclip_storage::parent(clip));
        return FVM_OK;
    }
    if (load_name(name, "numChildren"))
    {
        if (!display_matches(clip, DisplayContainerType))
        {
            return FVM_NOT_FOUND;
        }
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
    const FVM_Result result = fvm_movieclip_get_action_property(context, clip, id, &out);
    if (result == FVM_OK && (id == FVM_AVM1_PROPERTY_XSCALE || id == FVM_AVM1_PROPERTY_YSCALE ||
                            id == FVM_AVM1_PROPERTY_ALPHA))
    {
        out.number /= FVM_AVM2_DISPLAY_PERCENT;
    }
    return result;
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result set_display_property(FVM_Context *context, FVM_Object *clip, const FVM_Value &name, bool movieclip,
                                 const FVM_Value &value)
{
    const unsigned int id = display_property(name, movieclip);
    if (id == FVM_AVM1_PROPERTY_COUNT || id == FVM_AVM1_PROPERTY_CURRENT_FRAME ||
        id == FVM_AVM1_PROPERTY_TOTAL_FRAMES)
    {
        return raise_error(context, NativeReferenceError, "Display property is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    FVM_Value converted = value;
    const Type type = id == FVM_AVM1_PROPERTY_NAME ? StringType :
        id == FVM_AVM1_PROPERTY_VISIBLE ? BooleanType : NumberType;
    const FVM_Result result = coerce(context, converted, type);
    if (result != FVM_OK)
    {
        return result;
    }
    if (id == FVM_AVM1_PROPERTY_VISIBLE)
    {
        fvm_value_number(&converted, converted.boolean ? 1 : 0);
    }
    else if (id == FVM_AVM1_PROPERTY_XSCALE || id == FVM_AVM1_PROPERTY_YSCALE || id == FVM_AVM1_PROPERTY_ALPHA)
    {
        converted.number *= FVM_AVM2_DISPLAY_PERCENT;
    }
    return fvm_movieclip_set_action_property(context, clip, id, converted);
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool has_display_method(const FVM_Value &name)
{
    return load_name(name, "getChildByName") || load_name(name, "addChild") ||
        load_name(name, "removeChild") || load_name(name, "getChildAt") || load_name(name, "getChildIndex") ||
        load_name(name, "removeChildAt") || load_name(name, "contains");
}


namespace
{


/* EN: Read a child by display order, or project a direct child's order index.
 * RU: Прочитать потомка по порядку либо вычислить индекс прямого потомка. */
FVM_Result ordered_child(FVM_Object &clip, FVM_ExecutionWorkScope &work, const FVM_Value &arg,
                         bool index_of, bool remove, FVM_Value &out)
{
    using namespace fvm_movieclip_storage;
    FVM_Context *context = clip.owner;
    FVM_Object *children = 0;
    FVM_Result status = fvm_movieclip_scene_children(&clip, &children);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<unsigned long> order;
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        order.push_back(i->first);
    }
    status = fvm_depth_order::sort(order, work);
    if (status != FVM_OK)
    {
        return status;
    }
    if (index_of)
    {
        if (arg.type == FVM_VALUE_OBJECT && parent(arg.object) == &clip)
        {
            for (size_t i = 0; i < order.size(); ++i)
            {
                if (children->indexed.find(order[i])->second.object == arg.object)
                {
                    fvm_value_number(&out, static_cast<double>(i));
                    return FVM_OK;
                }
            }
        }
        return raise_error(context, NativeArgumentError, "DisplayObject is not a child of this container",
            FVM_AVM2_DISPLAY_NOT_CHILD);
    }
    FVM_Value number = arg;
    status = coerce(context, number, IntType);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!(number.number >= 0 && number.number < static_cast<double>(order.size())))
    {
        return raise_error(context, NativeRangeError, "Display child index is out of bounds",
            FVM_AVM2_DISPLAY_CHILD_BOUNDS);
    }
    out = children->indexed.find(order[static_cast<size_t>(number.number)])->second;
    if (remove)
    {
        FVM_ObjectRootScope retained(context, out.object);
        return fvm_movieclip_scene_remove(context, out.object);
    }
    return FVM_OK;
}
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
FVM_Result call_display(FVM_Object *clip, const FVM_Value &name, size_t count, const FVM_Value *args,
                        FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    using namespace fvm_movieclip_storage;
    if (!has_display_method(name))
    {
        return FVM_UNSUPPORTED;
    }
    if (!display_matches(clip, DisplayContainerType))
    {
        return FVM_NOT_FOUND;
    }
    if (count != 1)
    {
        return raise_error(clip->owner, NativeArgumentError, "Display list method takes one argument",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool index_of = load_name(name, "getChildIndex");
    const bool remove_at = load_name(name, "removeChildAt");
    if (index_of || remove_at || load_name(name, "getChildAt"))
    {
        return ordered_child(*clip, work, args[0], index_of, remove_at, out);
    }
    if (load_name(name, "contains"))
    {
        FVM_Object *object = loader_instance(clip->owner, DisplayObjectType, args[0]) ? args[0].object : 0;
        while (object && object != clip)
        {
            const FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            object = parent(object);
        }
        fvm_value_boolean(&out, object == clip);
        return FVM_OK;
    }
    const bool add = load_name(name, "addChild");
    if (add || load_name(name, "removeChild"))
    {
        FVM_Context *context = clip->owner;
        if (loader_info(clip) || !loader_instance(context, DisplayObjectType, args[0]))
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
    if (args[0].type != FVM_VALUE_STRING)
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
