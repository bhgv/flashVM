/* Copyright (c) 2026 bhgv
 * [GC:] EN: Insert and replace ordered E4X children and inspect their properties.
 * RU: Вставлять и заменять упорядоченных детей E4X и проверять их свойства.
 */
#include "xml_edit.hpp"
#include "xml_notification.hpp"
#include "xml_value.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"

#define FVM_E4X_CYCLE_ERROR 1118U /* A node cannot contain itself or an ancestor. */

namespace fvm_avm2
{
namespace
{
using fvm_xml::Slots;
using fvm_xml::object;
typedef fvm_detail::vector<FVM_Value> Values; /* [GC:] Caller-rooted staging values. */


/* EN: Borrow one XML wrapper if value represents exactly one item.
 * RU: Заимствовать обёртку XML, если value представляет ровно один узел. */
FVM_Object *single(FVM_Object &value)
{
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        return &value;
    }
    return value.indexed.size() == 1 ? value.indexed.begin()->second.object : 0;
}


/* [GC:] EN: Reject cycles and decide whether to copy an existing or namespace-sensitive node.
 * RU: Отклонить циклы и определить, требуется ли копия занятого или зависимого от пространства узла. */
FVM_Result insert_item(FVM_Object &item, FVM_Object &receiver, bool copy, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Object *node = xml_node(item);
    FVM_Object *state = fvm_xml::state(item.owner, node);
    if (!node || copy)
    {
        return xml_copy_edit_item(item, receiver, work, out);
    }
    unsigned int depth = 0;
    for (FVM_Object *parent = &receiver; parent; parent = fvm_xml::edge(fvm_xml::state(item.owner, parent), "parent"))
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (parent == node)
        {
            return raise_error(item.owner, NativeTypeError, "An XML child cannot contain its parent", FVM_E4X_CYCLE_ERROR);
        }
        if (++depth > FVM_XML_MAX_DEPTH)
        {
            return FVM_UNSUPPORTED;
        }
    }
    const bool occupied = fvm_xml::edge(state, "parent") != 0;
    if (!copy && !occupied && fvm_xml::kind(state) == FVM_XML_ELEMENT &&
        fvm_xml::edge(node, "attributes")->properties.find("xmlns") ==
        fvm_xml::edge(node, "attributes")->properties.end())
    {
        FVM_Value inherited;
        const FVM_Result result = xml_namespace_uri(receiver, "", 0, false, work, inherited);
        if (result != FVM_OK)
        {
            return result;
        }
        copy = fvm_value_string_size(&inherited) != 0;
    }
    if (!copy && !occupied)
    {
        out = object(node);
        return FVM_OK;
    }
    return xml_copy_edit_item(item, receiver, work, out);
}
} // namespace


/* [GC:] EN: Prepare an XML or XMLList insertion with unique child identities.
 * RU: Подготовить вставку XML или XMLList с уникальными идентичностями детей. */
FVM_Result xml_prepare_children(FVM_Object &value, FVM_Object &receiver, bool copy, FVM_ExecutionWorkScope &work, Values &incoming)
{
    const bool list = value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST;
    const size_t count = list ? value.indexed.size() : 1;
    fvm_detail::map<size_t, bool> used;
    incoming.resize(count);
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result cost = work.step();
        if (cost != FVM_OK)
        {
            return cost;
        }
        FVM_Object &item = list ? *value.indexed.find(i)->second.object : value;
        FVM_Object *node = xml_node(item);
        const size_t identity = reinterpret_cast<size_t>(node);
        const bool duplicate = list && node && used.find(identity) != used.end();
        const FVM_Result result = insert_item(item, receiver, copy || duplicate, work, incoming[i]);
        if (result != FVM_OK)
        {
            return result;
        }
        if (list && node)
        {
            used[identity] = true;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Replace a range with rooted children, leaving the remaining order untouched.
 * RU: Заменить диапазон удерживаемыми детьми, сохранив порядок остальных узлов. */
FVM_Result xml_splice_children(FVM_Object &node, size_t position, bool replace, const Values &incoming, FVM_ExecutionWorkScope &work)
{
    FVM_Object &data = *fvm_xml::state(node.owner, &node);
    const Slots &children = data.indexed;
    const size_t end = children.size();
    if (position > end)
    {
        position = end;
    }
    Slots replacement;
    for (size_t i = 0; i <= end; ++i)
    {
        FVM_Result result = work.step();
        if (result == FVM_OK && i == position)
        {
            for (size_t j = 0; j < incoming.size() && result == FVM_OK; ++j)
            {
                result = xml_push_child(replacement, incoming[j]);
            }
        }
        if (result == FVM_OK && i < end && !(replace && i == position))
        {
            result = xml_push_child(replacement, children.find(i)->second);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const FVM_Result depth = xml_check_child_depth(node, incoming, false, work);
    if (depth != FVM_OK)
    {
        return depth;
    }
    fvm_xml::ChildArrayUpdate view(&data, replacement);
    xml_publish_children(node, data, replacement, view);
    return FVM_OK;
}


namespace
{


/* EN: Find an anchor within the current children or report absence.
 * RU: Найти опорный узел среди текущих детей либо сообщить, что его нет. */
FVM_Result anchor_index(FVM_Object &node, const FVM_Value &anchor, bool after,
                        FVM_ExecutionWorkScope &work, size_t &position)
{
    const Slots &children = fvm_xml::state(node.owner, &node)->indexed;
    if (anchor.type == FVM_VALUE_NULL)
    {
        position = after ? 0 : children.size();
        return FVM_OK;
    }
    if (xml_value(node.owner, anchor))
    {
        FVM_Object *item = single(*anchor.object);
        FVM_Object *child = item ? xml_node(*item) : 0;
        for (Slots::const_iterator i = children.begin(); child && i != children.end(); ++i)
        {
            const FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (i->second.object == child)
            {
                position = i->first + static_cast<size_t>(after);
                return FVM_OK;
            }
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN: Wrap a whitespace-only child directly so parsing settings cannot erase it.
 * RU: Обернуть ребёнка из одних пробелов напрямую, сохранив его независимо от настроек разбора. */
FVM_Result whitespace_child(FVM_Context *context, FVM_Value &text)
{
    const size_t size = fvm_value_string_size(&text);
    if (size > FVM_XML_MAX_BYTES)
    {
        return FVM_NOT_FOUND;
    }
    for (size_t i = 0; i < size; ++i)
    {
        const char ch = text.string[i];
        if (ch != ' ' && ch != '\r' && ch != '\n' && ch != '\t')
        {
            return FVM_NOT_FOUND;
        }
    }
    FVM_Object *node = 0;
    FVM_Result result = fvm_xml::make_node(context, 0, 0, FVM_XML_TEXT, text, &node);
    if (result == FVM_OK)
    {
        FVM_Object *item = 0;
        result = xml_wrap_node(context, node, item);
        if (result == FVM_OK)
        {
            text = object(item);
        }
    }
    return result;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::child_call(FVM_Object &value, const FVM_Value &method, size_t count,
                                    const FVM_Value *args, FVM_Value &out)
{
    const bool append = core_name(method, "appendChild");
    const bool prepend = core_name(method, "prependChild");
    const bool set = core_name(method, "setChildren");
    const bool before = core_name(method, "insertChildBefore");
    const bool after = core_name(method, "insertChildAfter");
    const bool replace = core_name(method, "replace");
    const bool relative = before || after;
    if (!append && !prepend && !set && !relative && !replace)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = value.owner;
    if (count != (relative || replace ? 2U : 1U))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of XML child edit arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Object *item = single(value);
    if (!item)
    {
        return raise_error(context, NativeTypeError, "XML child method requires one item", FVM_AVM2_XML_SINGLE_ITEM_ERROR);
    }
    out = object(item);
    FVM_Object *node = xml_node(*item);
    FVM_Object *data = fvm_xml::state(context, node);
    if (!data || fvm_xml::kind(data) != FVM_XML_ELEMENT)
    {
        if (relative)
        {
            fvm_value_undefined(&out);
        }
        return FVM_OK;
    }
    FVM_NativeCallGuard guard(context);
    FVM_ObjectRootScope root(context, node);
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    if (set)
    {
        XmlName selector = XmlName();
        fvm_value_string(&selector.local, "*");
        selector.uri = object(0);
        FVM_Value ignored;
        return update_selection(value, selector, args, ignored);
    }
    XmlName selector;
    unsigned long index = 0;
    bool ordinal = false;
    if (replace)
    {
        const FVM_Result result = selection_name(args[0], false, selector, true);
        if (result != FVM_OK)
        {
            return result;
        }
        ordinal = selector.indexed && xml_index(selector.local, index);
        if (selector.attribute)
        {
            return FVM_OK;
        }
    }
    FVM_Value assigned = args[count - 1];
    if (!xml_value(context, assigned))
    {
        FVM_Result result = frame_.coerce_operand(assigned, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        result = whitespace_child(context, assigned);
        if (result == FVM_NOT_FOUND)
        {
            FVM_Value parsed;
            result = construct(NativeXml, 1, &assigned, false, parsed);
            if (result == FVM_OK)
            {
                assigned = parsed;
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_ObjectRootScope source(context, assigned.object);
    size_t position = index;
    if (relative)
    {
        const FVM_Result found = anchor_index(*node, args[0], after, work, position);
        if (found == FVM_NOT_FOUND)
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        if (found != FVM_OK)
        {
            return found;
        }
    }
    else if (append)
    {
        position = data->indexed.size();
    }
    Values incoming;
    FVM_ValueVectorRootScope roots(context, incoming);
    FVM_Result result = xml_prepare_children(*assigned.object, *node, replace, work, incoming);
    if (result != FVM_OK)
    {
        return result;
    }
    Values before_edit;
    FVM_ValueVectorRootScope prior(context, before_edit);
    result = xml_capture_notification_children(*node, work, before_edit);
    if (result != FVM_OK)
    {
        return result;
    }
    result = replace && !ordinal ? xml_replace_named_children(*node, selector, incoming, false, work, false) :
        xml_splice_children(*node, position, replace, incoming, work);
    return result == FVM_OK ? notify_children(*node, before_edit) : result;
}
}
