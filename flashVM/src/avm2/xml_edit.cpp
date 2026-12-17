/* Copyright (c) 2026 bhgv
 * [GC:] EN: Prepare named E4X child edits before publishing parent and child edges.
 * RU: Подготавливать изменения детей E4X перед публикацией связей родителя и детей.
 */
#include "xml_value.hpp"
#include "xml_edit.hpp"
#include "xml_notification.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/xml/xml_internal.hpp"

namespace fvm_avm2
{
using fvm_xml::Slots;
using fvm_xml::object;
const unsigned int AmbiguousXmlTarget = 1089; /* XMLList assignment requires a singleton target. */


/* EN: Borrow the element item for a writable XML or singleton XMLList.
 * RU: Заимствовать элемент из изменяемого XML или XMLList из одного элемента. */
static FVM_Object *editable_node(FVM_Object &value)
{
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        return xml_node(value);
    }
    return value.indexed.size() == 1 ? xml_node(*value.indexed.begin()->second.object) : 0;
}


/* [GC:] EN: Copy inherited namespace bindings into a detached clone, preserving own declarations.
 * RU: Скопировать унаследованные пространства в отделённый клон, сохраняя собственные объявления. */
FVM_Result xml_retain_bindings(FVM_Object &source, FVM_Object &clone, FVM_Object &receiver,
                             FVM_ExecutionWorkScope &work)
{
    FVM_Object *attributes = fvm_xml::edge(&clone, "attributes");
    fvm_xml::Properties &target = attributes->properties;
    FVM_Object *parent = fvm_xml::edge(fvm_xml::state(source.owner, &source), "parent");
    const FVM_Result bindings = fvm_xml::namespace_bindings(parent, true, target, work, false, attributes);
    if (bindings != FVM_OK)
    {
        return bindings;
    }
    if (target.find("xmlns") == target.end())
    {
        FVM_Value inherited;
        const FVM_Result found = xml_namespace_uri(receiver, "", 0, false, work, inherited);
        if (found != FVM_OK)
        {
            return found;
        }
        if (fvm_value_string_size(&inherited))
        {
            target["xmlns"] = empty_xml_uri();
        }
    }
    return target.size() <= FVM_XML_MAX_NODES ? FVM_OK : FVM_OUT_OF_MEMORY;
}


/* [GC:] EN: Make an independent detached replacement node or text for one rooted XML item.
 * RU: Создать отделённый узел или текст для одного удерживаемого элемента XML. */
FVM_Result xml_copy_edit_item(FVM_Object &item, FVM_Object &receiver, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Object *node = xml_node(item);
    FVM_Object *copy = 0;
    FVM_Result status = node ? fvm_xml::clone_node(item.owner, node, true, &copy, work, 0) :
        fvm_xml::make_node(item.owner, 0, 0, FVM_XML_TEXT, item.resource_result, &copy);
    if (status == FVM_OK)
    {
        FVM_ObjectRootScope root(item.owner, copy);
        if (node && fvm_xml::kind(fvm_xml::state(item.owner, node)) == FVM_XML_ELEMENT)
        {
            status = xml_retain_bindings(*node, *copy, receiver, work);
        }
        if (status == FVM_OK)
        {
            out = object(copy);
        }
    }
    return status;
}


/* [GC:] EN: Prepare a named empty element with the requested expanded name.
 * RU: Создать пустой элемент с указанным полным именем. */
FVM_Result xml_make_edit_element(FVM_Object &receiver, const XmlName &name, FVM_Value &out)
{
    FVM_Object *element = 0;
    const FVM_Result status = fvm_xml::make_node(receiver.owner, 0, 0, FVM_XML_ELEMENT, name.local, &element);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(receiver.owner, element);
    const FVM_Value uri = name.uri.type == FVM_VALUE_STRING ? name.uri : empty_xml_uri();
    const FVM_Result saved = fvm_xml::store_text(receiver.owner, fvm_xml::edge(element, "attributes"),
        "xmlns", uri.string, fvm_value_string_size(&uri));
    if (saved == FVM_OK)
    {
        out = object(element);
    }
    return saved;
}


/* EN: Append ordered children to a staged list within the existing XML node bound.
 * RU: Добавить упорядоченных детей в подготовленный список в пределах лимита XML. */
FVM_Result xml_push_child(Slots &slots, const FVM_Value &value)
{
    const size_t count = slots.size();
    if (count >= FVM_XML_MAX_NODES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    slots[count] = value;
    return FVM_OK;
}


/* [GC:] EN: Commit staged children and their parents after every allocation succeeds.
 * RU: Сохранить подготовленных детей и их родителей после завершения всех выделений. */
void xml_publish_children(FVM_Object &node, FVM_Object &data, Slots &replacement, fvm_xml::ChildArrayUpdate &view)
{
    for (Slots::const_iterator i = data.indexed.begin(); i != data.indexed.end(); ++i)
    {
        FVM_Object *child = fvm_xml::state(node.owner, i->second.object);
        child->properties.find("parent")->second = object(0);
    }
    data.indexed.swap(replacement);
    for (Slots::const_iterator i = data.indexed.begin(); i != data.indexed.end(); ++i)
    {
        FVM_Object *child = fvm_xml::state(node.owner, i->second.object);
        child->properties.find("parent")->second = object(&node);
    }
    view.publish();
}


/* EN: Match a child by its expanded name, including text only for the full wildcard.
 * RU: Сопоставить ребёнка по полному имени, включая текст только для полного шаблона. */
FVM_Result xml_child_matches(FVM_Object &node, const XmlName &name, FVM_ExecutionWorkScope &work, bool &found)
{
    FVM_Object *data = fvm_xml::state(node.owner, &node);
    if (fvm_xml::kind(data) != FVM_XML_ELEMENT)
    {
        found = core_name(name.local, "*") && name.uri.type == FVM_VALUE_NULL;
        return FVM_OK;
    }
    const FVM_Value label = fvm_xml::label(data);
    return match_xml_name(node, label.string, fvm_value_string_size(&label), name, work, found);
}


/* EN: Check one staged subtree under the remaining receiver depth budget.
 * RU: Проверить подготовленное поддерево в пределах оставшейся глубины родителя. */
static FVM_Result subtree_depth(FVM_Object &node, unsigned int limit, FVM_ExecutionWorkScope &work)
{
    const FVM_Result result = work.step();
    if (result != FVM_OK)
    {
        return result;
    }
    const Slots &children = fvm_xml::state(node.owner, &node)->indexed;
    if (!limit)
    {
        return children.empty() ? FVM_OK : FVM_UNSUPPORTED;
    }
    for (Slots::const_iterator i = children.begin(); i != children.end(); ++i)
    {
        const FVM_Result cost = subtree_depth(*i->second.object, limit - 1, work);
        if (cost != FVM_OK)
        {
            return cost;
        }
    }
    return FVM_OK;
}


/* EN/RU: See xml_edit.hpp. / См. xml_edit.hpp. */
FVM_Result xml_check_child_depth(FVM_Object &node, const fvm_detail::vector<FVM_Value> &incoming,
                                 bool nested, FVM_ExecutionWorkScope &work)
{
    if (incoming.empty())
    {
        return FVM_OK;
    }
    unsigned int occupied = static_cast<unsigned int>(nested);
    for (FVM_Object *parent = &node; parent; parent = fvm_xml::edge(fvm_xml::state(node.owner, parent), "parent"))
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (++occupied > FVM_XML_MAX_DEPTH)
        {
            return FVM_UNSUPPORTED;
        }
    }
    for (size_t i = 0; i < incoming.size(); ++i)
    {
        const FVM_Result result = subtree_depth(*incoming[i].object, FVM_XML_MAX_DEPTH - occupied, work);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Replace selected children with prepared nodes, preserving order and the first matched position.
 * RU: Заменить выбранных детей подготовленными узлами с сохранением порядка и первой позиции. */
FVM_Result xml_replace_named_children(FVM_Object &node, const XmlName &name, const fvm_detail::vector<FVM_Value> &incoming,
                            bool preserve_first, FVM_ExecutionWorkScope &work, bool create_missing)
{
    FVM_Object &data = *fvm_xml::state(node.owner, &node);
    Slots replacement;
    FVM_Object *kept = 0;
    bool matched = false;
    for (Slots::const_iterator i = data.indexed.begin(); i != data.indexed.end(); ++i)
    {
        FVM_Result status = work.step();
        bool found = false;
        if (status == FVM_OK)
        {
            status = xml_child_matches(*i->second.object, name, work, found);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (!found)
        {
            status = xml_push_child(replacement, i->second);
        }
        else if (!matched)
        {
            if (preserve_first)
            {
                kept = i->second.object;
                status = xml_push_child(replacement, i->second);
            }
            else
            {
                for (size_t at = 0; at < incoming.size() && status == FVM_OK; ++at)
                {
                    status = xml_push_child(replacement, incoming[at]);
                }
            }
            matched = true;
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (!matched)
    {
        if (!create_missing)
        {
            return FVM_OK;
        }
        if (preserve_first)
        {
            return FVM_NOT_FOUND;
        }
        for (size_t at = 0; at < incoming.size(); ++at)
        {
            const FVM_Result status = xml_push_child(replacement, incoming[at]);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (incoming.empty())
        {
            return FVM_OK;
        }
    }
    const FVM_Result depth = xml_check_child_depth(node, incoming, kept != 0, work);
    if (depth != FVM_OK)
    {
        return depth;
    }
    fvm_xml::ChildArrayUpdate view(&data, replacement);
    if (kept)
    {
        FVM_Object &state = *fvm_xml::state(node.owner, kept);
        Slots content;
        if (!incoming.empty())
        {
            content[0] = incoming[0];
        }
        fvm_xml::ChildArrayUpdate child_view(&state, content);
        xml_publish_children(*kept, state, content, child_view);
    }
    xml_publish_children(node, data, replacement, view);
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::update_selection(FVM_Object &value, const XmlName &name,
                                          const FVM_Value *assigned, FVM_Value &out)
{
    unsigned long index;
    if (!name.attribute && name.indexed && xml_index(name.local, index))
    {
        return edit_index(value, index, assigned, out);
    }
    if (!assigned && value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST && value.indexed.size() != 1)
    {
        fvm_value_boolean(&out, true);
        return xml_delete_named(value, name, frame_.script_.work);
    }
    if (assigned && value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST && value.indexed.empty())
    {
        return write_empty_selection(value, name, *assigned, out);
    }
    if (name.attribute)
    {
        return update_attribute(value, name, assigned, out);
    }
    if (!assigned)
    {
        fvm_value_boolean(&out, true);
    }
    const bool wildcard = core_name(name.local, "*");
    if (!wildcard && !xml_local_name(name.local))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Context *context = value.owner;
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST && value.indexed.size() != 1)
    {
        return raise_error(context, NativeTypeError, "XML child edit requires one target", AmbiguousXmlTarget);
    }
    FVM_Object *node = editable_node(value);
    FVM_ObjectRootScope retained(context, node);
    FVM_Object *data = fvm_xml::state(context, node);
    if (!data || fvm_xml::kind(data) != FVM_XML_ELEMENT)
    {
        return FVM_OK;
    }
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    fvm_detail::vector<FVM_Value> incoming;
    FVM_ValueVectorRootScope roots(context, incoming);
    if (assigned && xml_value(context, *assigned))
    {
        FVM_Object &source = *assigned->object;
        const bool multiple = source.resource_kind == FVM_RESOURCE_AVM2_XML_LIST;
        const size_t count = multiple ? source.indexed.size() : 1;
        incoming.resize(count);
        for (size_t i = 0; i < count; ++i)
        {
            const FVM_Result cost = work.step();
            if (cost != FVM_OK)
            {
                return cost;
            }
            FVM_Object &item = multiple ? *source.indexed.find(i)->second.object : source;
            const FVM_Result copied = xml_copy_edit_item(item, *node, work, incoming[i]);
            if (copied != FVM_OK)
            {
                return copied;
            }
        }
    }
    if (!assigned || xml_value(context, *assigned))
    {
        fvm_detail::vector<FVM_Value> before;
        FVM_ValueVectorRootScope prior(context, before);
        FVM_Result result = xml_capture_notification_children(*node, work, before);
        if (result == FVM_OK)
        {
            result = xml_replace_named_children(*node, name, incoming, false, work);
        }
        return result == FVM_OK ? notify_children(*node, before) : result;
    }
    FVM_Value text = *assigned;
    FVM_Result result = frame_.coerce_operand(text, StringType, FVM_AVM2_NO_CLASS, true);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t size = fvm_value_string_size(&text);
    if (size > FVM_XML_MAX_BYTES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Object *content = 0;
    FVM_Object *previous = 0;
    const bool observed = xml_notifications_observed(*node);
    if (observed && !wildcard)
    {
        for (Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
        {
            bool matches;
            const FVM_Result tested = xml_child_matches(*i->second.object, name, work, matches);
            if (tested != FVM_OK)
            {
                return tested;
            }
            if (matches)
            {
                const Slots &entries = fvm_xml::state(context, i->second.object)->indexed;
                previous = entries.empty() ? 0 : entries.begin()->second.object;
                break;
            }
        }
    }
    FVM_ObjectRootScope previous_root(context, previous);
    if (size)
    {
        result = fvm_xml::make_node(context, 0, 0, FVM_XML_TEXT, text, &content);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope content_root(context, content);
        incoming.push_back(object(content));
    }
    result = xml_replace_named_children(*node, name, incoming, !wildcard, work);
    if (result != FVM_NOT_FOUND)
    {
        if (observed && content && result == FVM_OK)
        {
            FVM_Value detail;
            fvm_value_undefined(&detail);
            FVM_Object *wrapper = 0;
            if (previous)
            {
                result = xml_wrap_node(context, previous, wrapper);
                detail = object(wrapper);
            }
            return result == FVM_OK ? notify(*content, "textSet", text, detail) : result;
        }
        return result;
    }
    FVM_Value element;
    result = xml_make_edit_element(*node, name, element);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope added(context, element.object);
    if (content)
    {
        result = fvm_xml::append_new(element.object, fvm_xml::state(context, element.object),
            content, fvm_xml::state(context, content));
        if (result != FVM_OK)
        {
            return result;
        }
    }
    incoming.resize(1);
    incoming[0] = element;
    result = xml_replace_named_children(*node, name, incoming, false, work);
    if (observed && content && result == FVM_OK)
    {
        FVM_Value empty;
        fvm_value_undefined(&empty);
        return notify(*content, "textSet", text, empty);
    }
    return result;
}
}
