/* Copyright (c) 2026 bhgv
 * EN: Resolve AS3 child indices, names and transfer requests over the live scene.
 * RU: Разрешать индексы, имена и переносы потомков AS3 в текущей сцене.
 */
#include "fte_line_display.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "builtin_version.hpp"
#include "core_members.hpp"
#include "display_list.hpp"
#include "display_method_table.hpp"
#include "movie_security.hpp"
#include "../core/keyboard_state.hpp"
#include "../core/numeric_constants.h"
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
using namespace display_method_detail;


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
    unsigned int distance = 0;
    for (; node && node != &ancestor; node = script ? observable_display_parent(node) : parent(node))
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK || distance++ >= FVM_MOVIECLIP_QUERY_MAX_DEPTH)
        {
            return status != FVM_OK ? status : FVM_INVALID_ARGUMENT;
        }
    }
    found = node == &ancestor;
    return FVM_OK;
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


/* [GC:] EN: Remove the inclusive begin/end range from the original ordered
 * children of clip. Root every selected visible child before dispatch; callbacks
 * may move a selected child to another parent or insert new, unselected children.
 * Charge work to the caller; return the first error or undefined on success.
 * RU: Удалить включительный диапазон begin/end исходного списка детей clip.
 * Удержать выбранных видимых детей до событий; колбэк может перенести
 * выбранного ребёнка другому родителю или вставить новых, невыбранных.
 * Учитывать work вызывающего; вернуть первую ошибку либо undefined при успехе.
 */
FVM_Result remove_range(FVM_Object &clip, FVM_Object &children, const Order &order,
    double begin, double end, FVM_ExecutionWorkScope &work, DisplayEvents &events, FVM_Value &out)
{
    const bool tail = end == FVM_INT32_MAX_NUMBER;
    if (begin > end || (!tail && (begin < 0 || begin >= order.size() ||
        end < 0 || end >= order.size())))
    {
        return raise_error(clip.owner, NativeRangeError, "Display child range is out of bounds",
            FVM_AVM2_DISPLAY_CHILD_BOUNDS);
    }
    fvm_value_undefined(&out);
    if (begin < 0 || begin >= order.size())
    {
        return FVM_OK;
    }
    const size_t last = tail ? order.size() - 1 : static_cast<size_t>(end);
    fvm_detail::vector<FVM_Value> selected;
    FVM_ValueVectorRootScope roots(clip.owner, selected);
    for (size_t i = static_cast<size_t>(begin); i <= last; ++i)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Object *child = at(children, order, i);
        if (child && FramePhases::visible_child(child))
        {
            selected.push_back(object(child));
        }
    }
    for (size_t i = 0; i < selected.size(); ++i)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Object *child = selected[i].object;
        FVM_Object *current = parent(child);
        if (current)
        {
            FVM_ObjectRootScope parent_root(clip.owner, current);
            FVM_Value ignored;
            status = remove(*current, child, events, ignored);
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    return FVM_OK;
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
            status = fvm_scene_order::reorder(children, order, prior, destination, work);
        }
    }
    else
    {
        bool cycle;
        status = contains(child, &clip, work, cycle);
        if (status != FVM_OK)
        {
            return status;
        }
        if (cycle || is_stage(clip.owner, object(&child)))
        {
            return raise_error(clip.owner, NativeArgumentError, "Cannot add an ancestor as a child", FVM_AVM2_DISPLAY_CYCLE);
        }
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
            if (status != FVM_OK)
            {
                return status;
            }
        }
        status = fvm_scene_order::attach(clip, children, child, order, index, work);
        if (status != FVM_OK)
        {
            return status;
        }
        const bool staged = attached_to_stage(&child);
        if (was_staged && !staged)
        {
            fvm_stage_focus_detached(clip.owner, &child);
            discard_detached_pointer(clip.owner);
        }
        status = events.after_add(child, !was_staged && staged, true);
    }
    if (status == FVM_OK)
    {
        out = fvm_movieclip_storage::object(&child);
    }
    return status;
}
}


/* [GC:] EN/RU: See display_list.hpp. / См. display_list.hpp. */
FVM_Result DisplayOperation::call(FVM_Object &clip, const FVM_Value &name, size_t count,
                                 const FVM_Value *args, FVM_Value &out)
{
    using namespace display_method_detail;
    FVM_Context *context = clip.owner;
    const bool focus = core_name(name, "isFocusInaccessible");
    if (clip.resource_kind == FVM_RESOURCE_AVM2_STAGE && (focus || core_name(name, "invalidate")))
    {
        if (count)
        {
            return raise_error(context, NativeArgumentError, "Stage method takes no arguments",
                               FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        fvm_value_undefined(&out);
        return focus ? stage_focus_inaccessible(clip, frame_.script_.root, out) : invalidate_stage(clip);
    }
    if (fte_atom_arity(&clip, name) != FVM_AVM2_NO_METHOD)
    {
        return fte_atom_method(clip, name, count, args, out);
    }
    const DisplayMethod *method = find_method(name);
    if (method && method->op == StopAll)
    {
        return TimelineOperation(frame_).stop_all(clip, count, out);
    }
    if (!method || (method->op == RemoveRange &&
        native_api_level(frame_.script_.movie.swf_version, frame_.script_.movie.api_profile) < FVM_AVM2_API_FP11_0))
    {
        if (display_geometry_arity(name, &clip, frame_.script_.movie.swf_version) != FVM_AVM2_NO_METHOD)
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
    const bool range = method->op == RemoveRange;
    if (range ? count > 2 : count != (method->second == VoidType ? 1U : 2U))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of display-list arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (method->mutation && loader_info(&clip))
    {
        return raise_error(context, NativeError, "The Loader owns its display list", FVM_AVM2_DISPLAY_LOADER_MUTATION);
    }
    if (stage && !stage_document(clip))
    {
        return FVM_NOT_FOUND;
    }
    const Operation op = method->op;
    const Type types[] = {method->first, method->second};
    const size_t operands = range ? 2 : count;
    fvm_detail::vector<FVM_Value> values(operands);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < operands; ++i)
    {
        if (i < count)
        {
            values[i] = args[i];
        }
        else
        {
            fvm_value_number(&values[i], i == 0 ? 0.0 : FVM_INT32_MAX_NUMBER);
        }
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
    if (op == GetHits || op == RestrictedHits)
    {
        FVM_Value x, y;
        FVM_Result result = fvm_object_get(context, values[0].object, "x", &x);
        if (result == FVM_OK)
        {
            result = fvm_object_get(context, values[0].object, "y", &y);
        }
        if (result != FVM_OK || x.type != FVM_VALUE_NUMBER || y.type != FVM_VALUE_NUMBER)
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
        return objects_at_point(clip, frame_.script_.root, x.number, y.number, op == RestrictedHits, work, out);
    }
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
    if (op == RemoveRange)
    {
        return remove_range(clip, *table, order, values[0].number, values[1].number, work, events, out);
    }
    if (op == GetNamed)
    {
        FVM_Value named_child;
        status = named(*table, order, values[0], work, named_child);
        if (status == FVM_OK)
        {
            status = check_display_script(context, named_child.object);
            if (status == FVM_OK)
            {
                out = named_child;
            }
        }
        return status;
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
        FVM_Object *child = FramePhases::visible_child(item);
        status = item ? check_display_script(context, child) : FVM_INVALID_ARGUMENT;
        if (status == FVM_OK)
        {
            out = fvm_movieclip_storage::object(child);
        }
        return status;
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
        return fvm_scene_order::reorder(*table, order, first, second, work);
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
