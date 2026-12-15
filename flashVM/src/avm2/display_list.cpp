/* Copyright (c) 2026 bhgv
 * EN: Resolve AS3 child indices, names and transfer requests over the live scene.
 * RU: Разрешать индексы, имена и переносы потомков AS3 в текущей сцене.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "display_list.hpp"
#include "display_events.hpp"
#include "display_geometry.hpp"
#include "input_events.hpp"
#include "input_target.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "events.hpp"
#include "frame_phases.hpp"
#include "stage.hpp"
#include "text_field.hpp"
#include "loader.hpp"
#include "timeline.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_order.hpp"
#include "../standard/movieclip_scene.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
using fvm_scene_order::Order;


/* EN: Classify known DisplayObjectContainer methods.
 * RU: Различать поддерживаемые методы DisplayObjectContainer. */
enum Operation
{
    GetAt,       /* Return a child by its current index. */
    GetIndex,    /* Return the index of a direct child. */
    GetNamed,    /* Find the bottommost direct child with a name. */
    Contains,    /* Test ancestry including the receiver itself. */
    Remove,      /* Detach a direct child. */
    RemoveAt,    /* Detach a child selected by index. */
    AppendChild,         /* Attach or move to the front of the list. */
    AddAt,       /* Attach or move to a chosen index. */
    SetIndex,    /* Move one current direct child. */
    Swap,        /* Exchange two current direct children. */
    SwapAt       /* Exchange children at two indices. */
};


/* EN: Describe positional operand types and whether the operation mutates the scene.
 * RU: Задать типы позиционных аргументов и признак изменения сцены. */
struct DisplayMethod
{
    const char *name; /* Counted public lookup against this spelling. */
    Operation op;   /* Native implementation. */
    Type first;     /* Coercion for the first required operand. */
    Type second;    /* Coercion for the second operand, or VoidType if absent. */
    bool mutation;  /* Loader owns placement and disallows this method. */
};

const DisplayMethod Methods[] = {
    {"getChildAt", GetAt, IntType, VoidType, false},
    {"getChildIndex", GetIndex, DisplayObjectType, VoidType, false},
    {"getChildByName", GetNamed, StringType, VoidType, false},
    {"contains", Contains, DisplayObjectType, VoidType, false},
    {"removeChild", Remove, DisplayObjectType, VoidType, true},
    {"removeChildAt", RemoveAt, IntType, VoidType, true},
    {"addChild", AppendChild, DisplayObjectType, VoidType, true},
    {"addChildAt", AddAt, DisplayObjectType, IntType, true},
    {"setChildIndex", SetIndex, DisplayObjectType, IntType, true},
    {"swapChildren", Swap, DisplayObjectType, DisplayObjectType, true},
    {"swapChildrenAt", SwapAt, IntType, IntType, true}
}; /* Standard Flash Player 9 containers and their declared arguments. */


/* EN: Find a display method by exact counted key.
 * RU: Найти метод списка по точному ключу с известной длиной. */
const DisplayMethod *find_method(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (core_name(name, Methods[i].name))
        {
            return Methods + i;
        }
    }
    return 0;
}


/* EN: Checked conversion of a previously coerced int into a native ordinal.
 * RU: Проверить уже приведённый int и получить индекс в нативном списке. */
FVM_Result position(FVM_Context *context, FVM_Value value, size_t count, bool append, size_t &index)
{
    if (value.number < 0 || value.number > count || (!append && value.number == count))
    {
        return raise_error(context, NativeRangeError, "Display child index is out of bounds", FVM_AVM2_DISPLAY_CHILD_BOUNDS);
    }
    index = static_cast<size_t>(value.number);
    return FVM_OK;
}


/* EN: Read the clip currently occupying an ordered native slot.
 * RU: Прочитать клип по заданному ключу нативной таблицы. */
FVM_Object *at(const FVM_Object &children, const Order &order, size_t index)
{
    const Slots::const_iterator slot = children.indexed.find(order[index]);
    return slot != children.indexed.end() && slot->second.type == FVM_VALUE_OBJECT ? slot->second.object : 0;
}


/* EN: Resolve a direct child's order index, charging the scan to the calling frame.
 * RU: Найти индекс непосредственного потомка с учётом бюджета вызывающего кадра. */
FVM_Result child_index(FVM_Object &clip, FVM_Object &child, const FVM_Object &table, const Order &order,
                       FVM_ExecutionWorkScope &work, size_t &index)
{
    if (parent(&child) == &clip)
    {
        for (size_t i = 0; i < order.size(); ++i)
        {
            const FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            if (at(table, order, i) == &child)
            {
                index = i;
                return FVM_OK;
            }
        }
    }
    return raise_error(clip.owner, NativeArgumentError, "DisplayObject is not a child of this container",
        FVM_AVM2_DISPLAY_NOT_CHILD);
}


/* EN: Find the first name match in painter order. Preserve counted UTF-8 bytes.
 * RU: Найти первое совпадение имени в порядке отрисовки, сравнивая все байты UTF-8. */
FVM_Result named(const FVM_Object &table, const Order &order, const FVM_Value &name,
                 FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const size_t length = fvm_value_string_size(&name);
    for (size_t i = 0; i < order.size(); ++i)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Object *clip = at(table, order, i);
        FVM_Value value;
        if (clip && field(clip, "_name", value) == FVM_OK && value.type == FVM_VALUE_STRING &&
            length == fvm_value_string_size(&value) && (!length || std::memcmp(name.string, value.string, length) == 0))
        {
            out = fvm_movieclip_storage::object(FramePhases::visible_child(clip));
            return FVM_OK;
        }
    }
    out = fvm_movieclip_storage::object(0);
    return FVM_OK;
}


/* EN: Follow the bounded parent chain for membership and insertion checks.
 * RU: Проверить принадлежность или цикл вставки в ограниченной цепочке родителей. */
FVM_Result contains(FVM_Object &ancestor, FVM_Object *node, FVM_ExecutionWorkScope &work, bool &found, bool script = false)
{
    const bool stage = is_stage(ancestor.owner, fvm_movieclip_storage::object(&ancestor));
    FVM_Object *document = stage ? stage_document(ancestor) : 0;
    unsigned int distance = 0;
    for (; node && node != &ancestor; node = script ? observable_display_parent(node) : parent(node))
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK || distance++ >= FVM_MOVIECLIP_QUERY_MAX_DEPTH)
        {
            return status != FVM_OK ? status : FVM_INVALID_ARGUMENT;
        }
        if (node == document)
        {
            found = true;
            return FVM_OK;
        }
    }
    found = node == &ancestor;
    return FVM_OK;
}


/* EN: Query the single host-owned Stage child with the normal list contracts.
 * RU: Найти единственного потомка Stage хоста по обычным правилам списка. */
FVM_Result stage_child(FVM_Object &stage, Operation op, const FVM_Value &value, FVM_Value &out)
{
    FVM_Object *document = stage_document(stage);
    if (op == GetAt)
    {
        size_t index = 0;
        const FVM_Result result = position(stage.owner, value, document ? 1 : 0, false, index);
        if (result == FVM_OK)
        {
            out = fvm_movieclip_storage::object(document);
        }
        return result;
    }
    if (op == GetNamed)
    {
        FVM_Value name;
        const bool found = document && field(document, "_name", name) == FVM_OK && name.type == FVM_VALUE_STRING &&
            fvm_value_string_size(&value) == fvm_value_string_size(&name) &&
            !std::memcmp(value.string, name.string, fvm_value_string_size(&name));
        out = fvm_movieclip_storage::object(found ? document : 0);
        return FVM_OK;
    }
    if (op == GetIndex && document && value.object == document)
    {
        fvm_value_number(&out, 0);
        return FVM_OK;
    }
    return raise_error(stage.owner, NativeArgumentError, "DisplayObject is not a child of Stage", FVM_AVM2_DISPLAY_NOT_CHILD);
}


/* [GC:] EN: Retain the return value while detaching the child.
 * RU: Удержать возвращаемого потомка во время отсоединения. */
FVM_Result remove(FVM_Object &clip, FVM_Object *child, DisplayEvents &events, FVM_Value &out)
{
    if (!child || parent(child) != &clip)
    {
        return raise_error(clip.owner, NativeArgumentError, "DisplayObject is not a child of this container",
            FVM_AVM2_DISPLAY_NOT_CHILD);
    }
    FVM_ObjectRootScope retained(clip.owner, child);
    FVM_Result status = events.before_remove(*child, 0);
    if (status == FVM_OK && parent(child) == &clip)
    {
        status = fvm_movieclip_scene_remove(clip.owner, child);
    }
    if (status == FVM_OK)
    {
        discard_detached_pointer(clip.owner);
        out = fvm_movieclip_storage::object(child);
    }
    return status;
}


/* EN: Move a published child to another painter index, preserving native depth.
 * RU: Перенести опубликованного потомка на другой индекс, сохранив нативную глубину. */
FVM_Result reorder(FVM_Object &children, Order &order, size_t from, size_t to, FVM_ExecutionWorkScope &work)
{
    if (from == to)
    {
        return FVM_OK;
    }
    const FVM_Result status = fvm_scene_order::move(order, from, to, work);
    return status == FVM_OK ? fvm_scene_order::publish(children, order, work) : status;
}


/* [GC:] EN: Insert child at a validated index or transfer it from its previous parent.
 * RU: Вставить потомка по допустимому индексу либо перенести из прежнего родителя. */
FVM_Result add(FVM_Object &clip, FVM_Object &children, Order &order, FVM_Object &child, size_t index,
               bool append, FVM_ExecutionWorkScope &work, DisplayEvents &events, FVM_Value &out)
{
    FVM_Result status;
    if (parent(&child) == &clip)
    {
        size_t prior;
        status = child_index(clip, child, children, order, work, prior);
        if (status == FVM_OK)
        {
            const size_t destination = index == order.size() ? index - 1 : index;
            status = reorder(children, order, prior, destination, work);
        }
    }
    else
    {
        bool cycle;
        status = contains(child, &clip, work, cycle);
        if (status == FVM_OK && (cycle || &child == clip.owner->swf_root))
        {
            return raise_error(clip.owner, NativeArgumentError, "Cannot add an ancestor as a child", FVM_AVM2_DISPLAY_CYCLE);
        }
        if (status == FVM_OK)
        {
            FVM_Object *former = parent(&child);
            const bool was_staged = attached_to_stage(&child);
            if (former)
            {
                status = events.before_remove(child, &clip);
                if (status != FVM_OK || parent(&child) != former)
                {
                    if (status == FVM_OK)
                    {
                        out = object(&child);
                    }
                    return status;
                }
                order.clear();
                status = fvm_scene_order::read(children, order, work);
                if (status == FVM_OK)
                {
                    status = position(clip.owner, number(append ? order.size() : index), order.size(), true, index);
                }
            }
            if (status == FVM_OK)
            {
                status = fvm_scene_order::attach(clip, children, child, order, index, work);
            }
            if (status == FVM_OK)
            {
                if (was_staged && !attached_to_stage(&child))
                {
                    discard_detached_pointer(clip.owner);
                }
                status = events.after_add(child, !was_staged && attached_to_stage(&child), true);
            }
        }
    }
    if (status == FVM_OK)
    {
        out = fvm_movieclip_storage::object(&child);
    }
    return status;
}
}


/* EN/RU: See display_list.hpp. / См. display_list.hpp. */
size_t display_arity(FVM_Object *clip, const FVM_Value &name)
{
    const DisplayMethod *method = find_method(name);
    if (method && clip && loader_instance(clip->owner, DisplayContainerType, fvm_movieclip_storage::object(clip)))
    {
        return method->second == VoidType ? 1 : 2;
    }
    const size_t geometry = display_geometry_arity(name, clip);
    const size_t field = clip ? text_arity(clip, name) : FVM_AVM2_NO_METHOD;
    return geometry != FVM_AVM2_NO_METHOD ? geometry :
        field != FVM_AVM2_NO_METHOD ? field : timeline_arity(name, display_matches(clip, MovieClipType));
}


/* EN/RU: See host_bindings.hpp. / См. host_bindings.hpp. */
bool has_display_method(FVM_Object *clip, const FVM_Value &name)
{
    return find_method(name) != 0 || display_geometry_arity(name, clip) != FVM_AVM2_NO_METHOD ||
        timeline_arity(name, true) != FVM_AVM2_NO_METHOD || dispatcher_method_name(name) ||
        (clip && text_arity(clip, name) != FVM_AVM2_NO_METHOD);
}


/* [GC:] EN/RU: See display_list.hpp. / См. display_list.hpp. */
FVM_Result DisplayOperation::call(FVM_Object &clip, const FVM_Value &name, size_t count,
                                 const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = clip.owner;
    const DisplayMethod *method = find_method(name);
    if (!method)
    {
        if (display_geometry_arity(name, &clip) != FVM_AVM2_NO_METHOD)
        {
            return DisplayGeometry(frame_).call(clip, name, count, args, out);
        }
        if (text_arity(&clip, name) != FVM_AVM2_NO_METHOD)
        {
            return TextOperation(frame_).call(clip, name, count, args, out);
        }
        return TimelineOperation(frame_).call(clip, name, count, args, out);
    }
    const bool stage = is_stage(context, fvm_movieclip_storage::object(&clip));
    if (!stage && !display_matches(&clip, DisplayContainerType))
    {
        return FVM_NOT_FOUND;
    }
    if (count != (method->second == VoidType ? 1U : 2U))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of display-list arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (method->mutation && loader_info(&clip))
    {
        return raise_error(context, NativeError, "The Loader owns its display list", FVM_AVM2_DISPLAY_LOADER_MUTATION);
    }
    if (method->mutation && stage)
    {
        return FVM_UNSUPPORTED;
    }
    const Operation op = method->op;
    const Type types[] = {method->first, method->second};
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result status = frame_.coerce_operand(values[i], types[i], FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        if (values[i].type == FVM_VALUE_NULL && op != Contains)
        {
            return raise_error(context, NativeTypeError, "Display-list argument must not be null", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
        }
    }
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    DisplayEvents events(work, frame_.available_, frame_.depth_ + 1);
    FVM_Object *child = types[0] == DisplayObjectType && values[0].type == FVM_VALUE_OBJECT ? values[0].object : 0;
    if (op == Contains)
    {
        bool found;
        const FVM_Result status = contains(clip, child, work, found, true);
        if (status == FVM_OK)
        {
            fvm_value_boolean(&out, found);
        }
        return status;
    }
    if (stage)
    {
        return stage_child(clip, op, values[0], out);
    }
    if (op == Remove)
    {
        return remove(clip, child, events, out);
    }
    FVM_Object *table = 0;
    FVM_Result status = fvm_movieclip_scene_children(&clip, &table);
    Order order;
    if (status == FVM_OK)
    {
        status = fvm_scene_order::read(*table, order, work);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (op == GetNamed)
    {
        return named(*table, order, values[0], work, out);
    }
    if (op == AppendChild || op == AddAt)
    {
        size_t target = order.size();
        if (op == AddAt)
        {
            status = position(context, values[1], order.size(), true, target);
        }
        return status == FVM_OK ? add(clip, *table, order, *child, target, op == AppendChild, work, events, out) : status;
    }
    size_t first, second;
    status = types[0] == IntType ? position(context, values[0], order.size(), false, first) :
        child_index(clip, *child, *table, order, work, first);
    if (status != FVM_OK)
    {
        return status;
    }
    if (op == GetAt || op == RemoveAt)
    {
        FVM_Object *item = at(*table, order, first);
        if (op == RemoveAt)
        {
            if (item && !FramePhases::visible_child(item))
            {
                out = fvm_movieclip_storage::object(0);
                return FVM_OK;
            }
            return remove(clip, item, events, out);
        }
        out = fvm_movieclip_storage::object(FramePhases::visible_child(item));
        return item ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (op == GetIndex)
    {
        fvm_value_number(&out, static_cast<double>(first));
        return FVM_OK;
    }
    status = types[1] == IntType ? position(context, values[1], order.size(), false, second) :
        child_index(clip, *values[1].object, *table, order, work, second);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_undefined(&out);
    if (op == SetIndex)
    {
        return reorder(*table, order, first, second, work);
    }
    if (first == second)
    {
        return FVM_OK;
    }
    const unsigned long slot = order[first];
    order[first] = order[second];
    order[second] = slot;
    return fvm_scene_order::publish(*table, order, work);
}
}
