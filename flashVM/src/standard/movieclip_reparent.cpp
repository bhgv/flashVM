/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish atomic AS3 ownership changes across native clip tables.
 * RU: Согласованно переносить владение между нативными таблицами клипов AS3.
 */
#include "movieclip_pointer_dirty.hpp"
#include "movieclip_order.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_state.hpp"
#include "text_edit.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/native_call_guard.hpp"

namespace fvm_scene_order
{
namespace
{
using namespace fvm_movieclip_storage;
const unsigned long FirstScriptSlot = FVM_MOVIECLIP_MAX_AUTHORED_DEPTH + 1; /* Above all PlaceObject depths. */
const unsigned long LastScriptSlot = FVM_MOVIECLIP_MAX_PUBLIC_DEPTH + FVM_MOVIECLIP_CHILD_SLOT_BIAS; /* Depth limit. */


/* EN: Choose a free script depth after the last script slot, or reuse a hole on overflow.
 * RU: Выбрать свободную глубину после последнего слота либо использовать пропуск. */
FVM_Result free_slot(const FVM_Object &table, const Order &order, unsigned long &out, FVM_ExecutionWorkScope &work)
{
    unsigned long next = FirstScriptSlot;
    for (size_t i = 0; i < order.size(); ++i)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (order[i] >= next)
        {
            next = order[i] + 1;
        }
    }
    if (next > LastScriptSlot)
    {
        next = FirstScriptSlot;
        while (next <= LastScriptSlot && table.indexed.find(next) != table.indexed.end())
        {
            const FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            ++next;
        }
    }
    out = next;
    return next <= LastScriptSlot ? FVM_OK : FVM_UNSUPPORTED;
}


/* EN: Find a source placement by its actual parent and native depth.
 * RU: Найти исходное размещение по текущему родителю и нативной глубине. */
FVM_Result source_slot(FVM_Object &parent_clip, FVM_Object &child, FVM_Object &data, FVM_Object *&table,
                       unsigned long &key)
{
    FVM_Object *parent_data = 0;
    long depth;
    FVM_Result status = state(&parent_clip, parent_data);
    if (status == FVM_OK)
    {
        status = fvm_movieclip_scene_children(&parent_clip, &table);
    }
    if (status == FVM_OK)
    {
        status = depth_field(&data, depth);
    }
    if (status == FVM_OK)
    {
        status = slot_key(parent_data, depth, key);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    const Slots::const_iterator prior = table->indexed.find(key);
    return prior != table->indexed.end() && prior->second.type == FVM_VALUE_OBJECT &&
        prior->second.object == &child ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Read the counted native name of a child without script dispatch.
 * RU: Прочитать нативное имя потомка с учётом длины и без вызовов скрипта. */
fvm_detail::string child_name(FVM_Object &child)
{
    FVM_Value name;
    if (field(&child, "_name", name) != FVM_OK || name.type != FVM_VALUE_STRING)
    {
        return fvm_detail::string();
    }
    return fvm_detail::string(name.string, fvm_value_string_size(&name));
}


/* EN: Erase only a source name that still points to this child's display value.
 * RU: Удалить только привязку имени, всё ещё указывающую на этого потомка. */
void unlink_name(Properties &fields, const fvm_detail::string &name, const FVM_Object *child, const FVM_Object *display)
{
    const Properties::iterator entry = fields.find(name);
    if (entry != fields.end() && entry->second.type == FVM_VALUE_OBJECT &&
        (entry->second.object == child || entry->second.object == display))
    {
        fields.erase(name);
    }
}
}


/* [GC:] EN/RU: See movieclip_order.hpp. / См. movieclip_order.hpp. */
FVM_Result attach(FVM_Object &container, FVM_Object &table, FVM_Object &child, Order &order, size_t index,
                  FVM_ExecutionWorkScope &work, bool bind_name, const unsigned long *placement)
{
    FVM_Context *context = container.owner;
    FVM_NativeCallGuard guard(context);
    FVM_Object *data = 0;
    if (child.owner != context || table.owner != context || state(&child, data) != FVM_OK ||
        fvm_movieclip_is_class_prototype(&child) || index > order.size() || order.size() >= FVM_MOVIECLIP_RENDER_MAX_CHILDREN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int distance = 0;
    for (FVM_Object *ancestor = &container; ancestor; ancestor = parent(ancestor))
    {
        if (ancestor == &child || ancestor->owner != context || distance++ >= FVM_MOVIECLIP_QUERY_MAX_DEPTH)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    unsigned long key = placement ? *placement : 0;
    if (placement && (key < FVM_MOVIECLIP_CHILD_SLOT_BIAS || key > LastScriptSlot ||
        table.indexed.find(key) != table.indexed.end()))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = placement ? FVM_OK : free_slot(table, order, key, work);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Object *old_parent = parent(&child), *old_table = 0;
    unsigned long old_key = 0;
    if (old_parent)
    {
        if (old_parent == &container || old_parent->owner != context)
        {
            return FVM_INVALID_ARGUMENT;
        }
        status = source_slot(*old_parent, child, *data, old_table, old_key);
        if (status != FVM_OK)
        {
            return status;
        }
        for (size_t i = 0; i < old_table->indexed.size(); ++i)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    order.push_back(key);
    status = move(order, order.size() - 1, index, work);
    if (status != FVM_OK)
    {
        return status;
    }

    /* [GC:] Prepare every replacement map while both live parents still retain the original graph. */
    Slots incoming = table.indexed;
    Properties order_fields = table.properties;
    Properties bindings = container.properties;
    Properties attached = data->properties;
    Slots outgoing;
    Properties old_bindings;
    const fvm_detail::string name = child_name(child);
    FVM_Object *display = fvm_movieclip_text_field(&child);
    if (!display)
    {
        display = &child;
    }
    if (old_parent)
    {
        outgoing = old_table->indexed;
        old_bindings = old_parent->properties;
        outgoing.erase(old_key);
        unlink_name(old_bindings, name, &child, display);
        if (name.size())
        {
            unlink_name(old_bindings, fvm_detail::string(), &child, display);
        }
    }
    if (bind_name && name.size() && bindings.find(name) == bindings.end())
    {
        bindings[name] = object(display);
    }
    incoming[key] = object(&child);
    attached["parent"] = object(&container);
    attached["depth"] = number(key - FVM_MOVIECLIP_CHILD_SLOT_BIAS);
    attached["detached"] = number(FVM_MOVIECLIP_ATTACHED_STATE);
    attached.erase("avm1_parent");
    /* A PlaceObject clipping interval belongs to the source timeline's depth space. */
    attached.erase("clip_depth");
    status = stage(context, order, order_fields, work);
    if (status != FVM_OK)
    {
        return status;
    }

    /* [GC:] Commit without allocating, detaching playback or invoking script between the swaps. */
    if (old_parent)
    {
        old_table->indexed.swap(outgoing);
        fvm_pointer::structure(*old_table);
        old_parent->properties.swap(old_bindings);
    }
    table.indexed.swap(incoming);
    fvm_pointer::structure(table);
    table.properties.swap(order_fields);
    container.properties.swap(bindings);
    data->properties.swap(attached);
    return FVM_OK;
}
}
