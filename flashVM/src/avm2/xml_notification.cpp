/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain and deliver E4X mutation callbacks without exposing tree internals.
 * RU: Удерживать и вызывать обработчики правок E4X без доступа к внутреннему дереву.
 */
#include "xml_notification.hpp"
#include "xml_value.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using fvm_xml::object;
typedef fvm_detail::vector<FVM_Value> Values; /* Managed wrappers or rooted raw XML nodes by caller agreement. */
typedef fvm_detail::map<size_t, bool> Identities; /* Borrowed object identities retained by the associated values. */
const char ObserverKey[] = "__avm2_xml_notification"; /* Private callback slot on a raw node or an attribute wrapper. */


/* EN: Read the current parent of a raw node or an attribute wrapper.
 * RU: Прочитать текущего родителя внутреннего узла или обёртки атрибута. */
FVM_Object *parent(FVM_Object &node)
{
    return node.resource_kind == FVM_RESOURCE_AVM2_XML ?
        xml_attribute_owner(node) : fvm_xml::edge(fvm_xml::state(node.owner, &node), "parent");
}


/* [GC:] EN: Convert a rooted identity to a script-visible XML wrapper.
 * RU: Получить видимую скрипту обёртку удерживаемого узла. */
FVM_Result wrap(FVM_Object &node, FVM_Value &out)
{
    FVM_Object *wrapper = &node;
    const FVM_Result result = node.resource_kind == FVM_RESOURCE_AVM2_XML ? FVM_OK :
        xml_wrap_node(node.owner, &node, wrapper);
    if (result == FVM_OK)
    {
        out = object(wrapper);
    }
    return result;
}


/* EN: Build differences in painter order while both snapshots are retained.
 * RU: Вычислить разницу в порядке отрисовки, пока оба снимка удерживаются. */
FVM_Result difference(const Values &source, const Identities &other, FVM_ExecutionWorkScope &work, Values &out)
{
    for (size_t i = 0; i < source.size(); ++i)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        if (other.find(reinterpret_cast<size_t>(source[i].object)) == other.end())
        {
            out.push_back(source[i]);
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See xml_notification.hpp. / См. xml_notification.hpp. */
bool xml_notification_method(const FVM_Value &name)
{
    return core_name(name, "notification") || core_name(name, "setNotification");
}


/* EN/RU: See xml_notification.hpp. / См. xml_notification.hpp. */
bool xml_notifications_observed(FVM_Object &node)
{
    size_t depth = 0;
    for (FVM_Object *at = &node; at && depth <= FVM_XML_MAX_DEPTH; at = parent(*at), ++depth)
    {
        if (fvm_xml::edge(at, ObserverKey))
        {
            return true;
        }
    }
    return false;
}


/* [GC:] EN/RU: See xml_notification.hpp. / См. xml_notification.hpp. */
FVM_Result xml_capture_notification_children(FVM_Object &node, FVM_ExecutionWorkScope &work, Values &before)
{
    if (xml_notifications_observed(node))
    {
        const fvm_xml::Slots &live = fvm_xml::state(node.owner, &node)->indexed;
        for (fvm_xml::Slots::const_iterator i = live.begin(); i != live.end(); ++i)
        {
            const FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            before.push_back(i->second);
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::notification_call(FVM_Object &value, const FVM_Value &name, size_t count,
                                           const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = value.owner;
    const bool set = core_name(name, "setNotification");
    if (count != static_cast<size_t>(set))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of XML notification arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (value.resource_kind != FVM_RESOURCE_AVM2_XML)
    {
        return raise_error(context, NativeTypeError, "XML notification requires an XML value",
                           FVM_AVM2_NONCALLABLE_ERROR);
    }
    FVM_Object *node = xml_node(value);
    FVM_Object &owner = node ? *node : value;
    if (!set)
    {
        out = object(fvm_xml::edge(&owner, ObserverKey));
        return FVM_OK;
    }
    FVM_Value callback = args[0];
    const FVM_Result result = frame_.coerce_operand(callback, FunctionType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (callback.type == FVM_VALUE_NULL)
    {
        owner.properties.erase(ObserverKey);
    }
    else
    {
        owner.properties[ObserverKey] = callback;
    }
    fvm_value_undefined(&out);
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::notify(FVM_Object &target, const char *command, const FVM_Value &value, const FVM_Value &detail)
{
    if (!xml_notifications_observed(target))
    {
        return FVM_OK;
    }
    Values args(5), path;
    FVM_ValueVectorRootScope arguments(target.owner, args);
    FVM_ValueVectorRootScope ancestry(target.owner, path);
    args[3] = value;
    args[4] = detail;
    fvm_value_string(&args[1], command);
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    for (FVM_Object *at = &target; at; at = parent(*at))
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK || path.size() > FVM_XML_MAX_DEPTH)
        {
            return charged == FVM_OK ? FVM_UNSUPPORTED : charged;
        }
        path.push_back(object(at));
    }
    FVM_Result result = wrap(target, args[2]);
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    for (size_t i = 0; i < path.size() && result == FVM_OK; ++i)
    {
        FVM_Object *node = path[i].object;
        if (FVM_Object *callback = fvm_xml::edge(node, ObserverKey))
        {
            FVM_ObjectRootScope callback_root(target.owner, callback);
            result = wrap(*node, args[0]);
            FVM_Value ignored;
            if (result == FVM_OK)
            {
                result = frame_.call_value(object(callback), receiver, args.size(), args.begin(), ignored);
            }
        }
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::notify_children(FVM_Object &node, const Values &before)
{
    if (!xml_notifications_observed(node))
    {
        return FVM_OK;
    }
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    const fvm_xml::Slots &live = fvm_xml::state(node.owner, &node)->indexed;
    Values after, removed, added;
    FVM_ValueVectorRootScope current(node.owner, after);
    Identities old_ids, new_ids;
    for (size_t i = 0; i < before.size(); ++i)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        old_ids[reinterpret_cast<size_t>(before[i].object)] = true;
    }
    for (fvm_xml::Slots::const_iterator i = live.begin(); i != live.end(); ++i)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        after.push_back(i->second);
        new_ids[reinterpret_cast<size_t>(i->second.object)] = true;
    }
    FVM_Result result = difference(before, new_ids, work, removed);
    if (result == FVM_OK)
    {
        result = difference(after, old_ids, work, added);
    }
    const bool replacement = !removed.empty() && !added.empty();
    FVM_Value detail;
    fvm_value_undefined(&detail);
    for (size_t i = replacement ? 1 : 0; i < removed.size() && result == FVM_OK; ++i)
    {
        FVM_Value previous;
        result = wrap(*removed[i].object, previous);
        if (result == FVM_OK)
        {
            result = notify(node, "nodeRemoved", previous, detail);
        }
    }
    if (replacement && result == FVM_OK)
    {
        result = wrap(*removed[0].object, detail);
    }
    for (size_t i = 0; i < added.size() && result == FVM_OK; ++i)
    {
        FVM_Value next;
        result = wrap(*added[i].object, next);
        if (result == FVM_OK)
        {
            result = notify(node, replacement && !i ? "nodeChanged" : "nodeAdded", next, detail);
        }
        fvm_value_undefined(&detail);
    }
    return result;
}
}
