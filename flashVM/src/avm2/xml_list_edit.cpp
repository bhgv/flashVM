/* Copyright (c) 2026 bhgv
 * [GC:] EN: Apply indexed XMLList changes to ordered slots and existing parent trees.
 * RU: Применять индексные изменения XMLList к списку и дереву родителя.
 */
#include "xml_edit.hpp"
#include "xml_value.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"

#define FVM_E4X_INDEXED_XML_ASSIGN 1087U /* Indexed assignment requires an XMLList. */

namespace fvm_avm2
{
namespace
{
using fvm_xml::Slots;
using fvm_xml::object;
typedef fvm_detail::vector<FVM_Value> Values; /* [GC:] Caller-rooted tree nodes or XML wrappers. */


/* EN: Borrow the tree parent and ordinal for an XML item selected from an element.
 * RU: Найти родителя и порядковый номер XML, выбранного из элемента. */
FVM_Result parent_index(FVM_Object *node, FVM_Object *&parent, size_t &position, FVM_ExecutionWorkScope &work)
{
    parent = node ? fvm_xml::edge(fvm_xml::state(node->owner, node), "parent") : 0;
    if (parent)
    {
        const Slots &children = fvm_xml::state(parent->owner, parent)->indexed;
        for (Slots::const_iterator i = children.begin(); i != children.end(); ++i)
        {
            const FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (i->second.object == node)
            {
                position = i->first;
                return FVM_OK;
            }
        }
        parent = 0;
    }
    return FVM_OK;
}


/* [GC:] EN: Stage the XMLList entries around one slot, preserving wrapper identity elsewhere.
 * RU: Подготовить записи XMLList вокруг позиции с сохранением остальных обёрток. */
FVM_Result stage_list(FVM_Object &value, size_t index, const Values &incoming, bool tree_nodes,
                      FVM_ExecutionWorkScope &work, Slots &replacement)
{
    const size_t end = value.indexed.size();
    for (size_t i = 0; i <= end; ++i)
    {
        FVM_Result result = work.step();
        if (result == FVM_OK && i == index)
        {
            for (size_t j = 0; j < incoming.size() && result == FVM_OK; ++j)
            {
                FVM_Value item = incoming[j];
                if (tree_nodes)
                {
                    FVM_Object *wrapped = 0;
                    result = xml_wrap_node(value.owner, item.object, wrapped);
                    item = object(wrapped);
                }
                if (result == FVM_OK)
                {
                    result = xml_push_child(replacement, item);
                }
            }
        }
        if (result == FVM_OK && i != index && i < end)
        {
            result = xml_push_child(replacement, value.indexed.find(i)->second);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::edit_index(FVM_Object &value, unsigned long key, const FVM_Value *assigned, FVM_Value &out)
{
    FVM_Context *context = value.owner;
    if (!assigned)
    {
        fvm_value_boolean(&out, true);
    }
    if (value.resource_kind != FVM_RESOURCE_AVM2_XML_LIST)
    {
        return assigned ? raise_error(context, NativeTypeError, "Indexed assignment requires XMLList",
                                       FVM_E4X_INDEXED_XML_ASSIGN) : FVM_OK;
    }
    if (assigned && key >= FVM_XML_MAX_NODES)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t index = key < value.indexed.size() ? key : value.indexed.size();
    if (index == value.indexed.size() && (!assigned || !value.resource_result_valid))
    {
        return assigned ? append_selected(value, *assigned) : FVM_OK;
    }
    FVM_NativeCallGuard guard(context);
    const Slots::const_iterator previous = value.indexed.find(index);
    FVM_Object *item = previous == value.indexed.end() ? 0 : previous->second.object;
    FVM_ObjectRootScope retained(context, item);
    FVM_Object *node = item ? xml_node(*item) : 0;
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    if (item && !node && assigned)
    {
        FVM_Value text;
        const FVM_Result result = attribute_text(*assigned, text);
        const Slots::const_iterator current = value.indexed.find(index);
        if (result == FVM_OK && current != value.indexed.end() && current->second.object == item)
        {
            xml_publish_attribute(*item, &text);
        }
        return result;
    }
    FVM_Value source;
    if (assigned)
    {
        source = *assigned;
        if (!xml_value(context, source))
        {
            if (node && fvm_xml::kind(fvm_xml::state(context, node)) == FVM_XML_ELEMENT)
            {
                XmlName wildcard = XmlName();
                fvm_value_string(&wildcard.local, "*");
                wildcard.uri = object(0);
                return update_selection(*item, wildcard, &source, out);
            }
            FVM_Result result = frame_.coerce_operand(source, StringType, FVM_AVM2_NO_CLASS, true);
            if (result == FVM_OK)
            {
                FVM_Value parsed;
                result = construct(NativeXml, 1, &source, false, parsed);
                if (result == FVM_OK)
                {
                    source = parsed;
                }
            }
            if (result != FVM_OK)
            {
                return result;
            }
            // EN: Coercion can run guest code and move the slot. Apply only to the same entry.
            // RU: Преобразование может изменить список. Применить правку к прежней записи.
            const Slots::const_iterator current = value.indexed.find(index);
            if (item ? current == value.indexed.end() || current->second.object != item : index != value.indexed.size())
            {
                return FVM_OK;
            }
        }
    }
    size_t position = 0;
    FVM_Object *parent = 0;
    FVM_Result result = parent_index(node, parent, position, work);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope parent_root(context, parent);
    Values incoming;
    FVM_ValueVectorRootScope roots(context, incoming);
    if (assigned)
    {
        FVM_ObjectRootScope source_root(context, source.object);
        if (parent)
        {
            result = xml_prepare_children(*source.object, *parent, false, work, incoming);
        }
        else if (source.object->resource_kind == FVM_RESOURCE_AVM2_XML_LIST)
        {
            const Slots &entries = source.object->indexed;
            for (Slots::const_iterator i = entries.begin(); result == FVM_OK && i != entries.end(); ++i)
            {
                result = work.step();
                if (result == FVM_OK)
                {
                    incoming.push_back(i->second);
                }
            }
        }
        else
        {
            incoming.push_back(source);
        }
    }
    if (result != FVM_OK)
    {
        return result;
    }
    Slots replacement;
    result = stage_list(value, index, incoming, parent != 0, work, replacement);
    if (result == FVM_OK && parent)
    {
        result = xml_splice_children(*parent, position, true, incoming, work);
    }
    if (result == FVM_OK)
    {
        if (item && !node)
        {
            xml_publish_attribute(*item, 0);
        }
        value.indexed.swap(replacement);
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::property_call(FVM_Object &value, const FVM_Value &name, size_t count,
                                       const FVM_Value *args, FVM_Value &out)
{
    const bool own = core_name(name, "hasOwnProperty");
    const bool enumerable = core_name(name, "propertyIsEnumerable");
    const bool identity = core_name(name, "valueOf");
    if (!own && !enumerable && !identity)
    {
        return FVM_NOT_FOUND;
    }
    if (count != (identity ? 0U : 1U))
    {
        return raise_error(value.owner, NativeArgumentError, "Wrong number of XML property arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (identity)
    {
        out = object(&value);
        return FVM_OK;
    }
    XmlName selector;
    FVM_Result result = selection_name(args[0], false, selector, true);
    if (result != FVM_OK)
    {
        return result;
    }
    unsigned long index;
    int present = 0;
    if (selector.indexed && !selector.attribute && xml_index(selector.local, index))
    {
        present = value.resource_kind == FVM_RESOURCE_AVM2_XML ? index == 0 : index < value.indexed.size();
    }
    else if (own)
    {
        result = xml_has_name(value, selector, frame_.script_.work, present);
    }
    if (result == FVM_OK)
    {
        fvm_value_boolean(&out, present);
    }
    return result;
}
}
