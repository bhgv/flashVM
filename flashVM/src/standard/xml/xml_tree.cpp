/* Copyright (c) 2026 bhgv
 * EN: Create managed XML nodes and publish bounded tree edits transactionally.
 * RU: Создание управляемых узлов XML и согласованное изменение дерева.
 */
#include "xml_internal.hpp"
#include "../base_state.hpp"
#include "../data/data_internal.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/property.h"

namespace fvm_xml
{
namespace
{
const fvm_detail::string state_key("$xmlState"); /* Own private node state binding. */
const fvm_detail::string parent_key("parent"); /* Preallocated parent edge on each node. */


/* EN: Copy ordered children while dropping one moved identity.
 * RU: Скопировать потомков в прежнем порядке, исключив перемещаемый узел. */
void without(const Slots &source, FVM_Object *skip, Slots &result)
{
    const unsigned long count = (unsigned long)source.size();
    for (unsigned long i = 0; i < count; ++i)
    {
        const Slots::const_iterator child = source.find(i);
        if (child != source.end() && child->second.object != skip)
        {
            const unsigned long next = (unsigned long)result.size();
            result[next] = child->second;
        }
    }
}


/* [GC:] EN: Collect each exact-case id into entries while traversing parsed descendants.
 * RU: Записать каждый атрибут id с точным регистром в entries при обходе узлов. */
FVM_Result visit_ids(FVM_Context *context, FVM_Object *node, Properties &entries, size_t depth,
    FVM_ExecutionWorkScope &work)
{
    FVM_Result result = work.step();
    FVM_Object *data = state(context, node);
    if (result != FVM_OK || !data || depth > FVM_XML_MAX_DEPTH)
    {
        return result == FVM_OK ? FVM_UNSUPPORTED : result;
    }
    FVM_Object *attributes = edge(node, "attributes");
    if (attributes)
    {
        const Properties::const_iterator id = attributes->properties.find("id");
        if (id != attributes->properties.end() && id->second.type == FVM_VALUE_STRING)
        {
            const FVM_Value &text = id->second;
            entries[fvm_detail::string(text.string, fvm_string_size(text))] = object(node);
        }
    }
    for (Slots::const_iterator i = data->indexed.begin(); result == FVM_OK && i != data->indexed.end(); ++i)
    {
        result = visit_ids(context, i->second.object, entries, depth + 1, work);
    }
    return result;
}
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Object *edge(const FVM_Object *owner, const char *name)
{
    if (!owner)
    {
        return 0;
    }
    const Properties::const_iterator field = owner->properties.find(name);
    return field != owner->properties.end() && field->second.type == FVM_VALUE_OBJECT ? field->second.object : 0;
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Object *state(FVM_Context *context, FVM_Object *node)
{
    if (!node || node->owner != context)
    {
        return 0;
    }
    const Properties::const_iterator property = node->properties.find(state_key);
    if (property == node->properties.end() || property->second.type != FVM_VALUE_OBJECT ||
        !property->second.object || property->second.object->owner != context)
    {
        return 0;
    }
    FVM_Object *data = property->second.object;
    const Properties::const_iterator type = data->properties.find("type");
    const Properties::const_iterator parent = data->properties.find(parent_key);
    if (type == data->properties.end() || type->second.type != FVM_VALUE_NUMBER ||
        (type->second.number != FVM_XML_ELEMENT && type->second.number != FVM_XML_TEXT &&
         type->second.number != FVM_XML_DOCUMENT && type->second.number != FVM_XML_COMMENT &&
         type->second.number != FVM_XML_INSTRUCTION) || parent == data->properties.end())
    {
        return 0;
    }
    return data;
}


/* EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
unsigned int kind(const FVM_Object *data)
{
    return (unsigned int)data->properties.find("type")->second.number;
}


/* EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Value label(const FVM_Object *data)
{
    const Properties::const_iterator value = data->properties.find("label");
    return value == data->properties.end() ? object(0) : value->second;
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result store_text(FVM_Context *context, FVM_Object *owner, const fvm_detail::string &key,
    const char *text, size_t size)
{
    FVM_Value value;
    FVM_Result result = fvm_value_string_bytes(&value, text, size);
    result = fvm_native_result(context, result, &value);
    if (result == FVM_OK)
    {
        owner->properties[key] = value;
    }
    return result;
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result make_node(FVM_Context *context, FVM_Object *prototype, FVM_Object *node_prototype,
    unsigned int type, const FVM_Value &text, FVM_Object **out)
{
    FVM_Object *node = 0, *data = 0, *attributes = 0;
    FVM_Result result = fvm_object_create(context, &node);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &data);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &attributes);
    }
    if (result == FVM_OK && type == FVM_XML_DOCUMENT)
    {
        result = fvm_data::initialize(context, node);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    node->prototype = prototype;
    node->properties["attributes"] = object(attributes);
    if (text.type == FVM_VALUE_NULL)
    {
        data->properties["label"] = text;
    }
    else
    {
        result = fvm_base_store_data(context, data, "label", text, false);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    data->properties["type"] = number(type);
    data->properties[parent_key] = object(0);
    data->properties["nodePrototype"] = object(node_prototype);
    node->properties[state_key] = object(data);
    node->attributes[state_key] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    if (type == FVM_XML_DOCUMENT)
    {
        node->attributes["idMap"] = FVM_XML_NAMESPACE_VERSION;
    }
    *out = node;
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result append_new(FVM_Object *parent_node, FVM_Object *parent_data, FVM_Object *child, FVM_Object *child_data)
{
    if (parent_data->indexed.size() >= FVM_XML_MAX_NODES)
    {
        return FVM_UNSUPPORTED;
    }
    const unsigned long slot = (unsigned long)parent_data->indexed.size();
    parent_data->indexed[slot] = object(child);
    child_data->properties.find(parent_key)->second = object(parent_node);
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result move_node(FVM_Context *context, FVM_Object *parent, FVM_Object *child, FVM_Object *before)
{
    FVM_Object *next_data = state(context, parent), *child_data = state(context, child);
    if (!next_data || !child_data || kind(next_data) == FVM_XML_TEXT || child == before ||
        edge(child_data, "parent") == parent)
    {
        return FVM_OK;
    }
    unsigned int depth = 0;
    for (FVM_Object *ancestor = parent; ancestor;)
    {
        FVM_Object *ancestor_data = state(context, ancestor);
        if (!ancestor_data || ++depth > FVM_XML_MAX_DEPTH || ancestor == child)
        {
            return FVM_OK;
        }
        ancestor = edge(ancestor_data, "parent");
    }
    FVM_Object *old_parent = edge(child_data, "parent");
    FVM_Object *old_data = state(context, old_parent);
    if (next_data->indexed.size() >= FVM_XML_MAX_NODES)
    {
        return FVM_UNSUPPORTED;
    }
    Slots previous, replacement;
    if (old_data)
    {
        without(old_data->indexed, child, previous);
    }
    bool inserted = false;
    const unsigned long count = (unsigned long)next_data->indexed.size();
    for (unsigned long i = 0; i < count; ++i)
    {
        const Slots::const_iterator existing = next_data->indexed.find(i);
        if (existing == next_data->indexed.end() || existing->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (existing->second.object == before)
        {
            const unsigned long slot = (unsigned long)replacement.size();
            replacement[slot] = object(child);
            inserted = true;
        }
        const unsigned long slot = (unsigned long)replacement.size();
        replacement[slot] = existing->second;
    }
    if (!inserted)
    {
        if (before)
        {
            return FVM_OK;
        }
        const unsigned long slot = (unsigned long)replacement.size();
        replacement[slot] = object(child);
    }
    /* [GC:] Every allocation is complete before publishing the two child lists and parent edge. */
    ChildArrayUpdate from(old_data, previous), to(next_data, replacement);
    if (old_data)
    {
        old_data->indexed.swap(previous);
    }
    next_data->indexed.swap(replacement);
    child_data->properties.find(parent_key)->second = object(parent);
    from.publish();
    to.publish();
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result remove_node(FVM_Context *context, FVM_Object *node)
{
    FVM_Object *data = state(context, node);
    FVM_Object *parent_data = state(context, edge(data, "parent"));
    if (parent_data)
    {
        Slots previous;
        without(parent_data->indexed, node, previous);
        ChildArrayUpdate view(parent_data, previous);
        parent_data->indexed.swap(previous);
        data->properties.find(parent_key)->second = object(0);
        view.publish();
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result clone_node(FVM_Context *context, FVM_Object *node, bool deep, FVM_Object **out,
    FVM_ExecutionWorkScope &work, unsigned int depth)
{
    FVM_Result result = work.step();
    if (result != FVM_OK || depth > FVM_XML_MAX_DEPTH)
    {
        return result == FVM_OK ? FVM_UNSUPPORTED : result;
    }
    FVM_Object *data = state(context, node);
    if (!data)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int type = kind(data);
    FVM_Value text;
    if (!node->prototype)
    {
        text = label(data);
    }
    else
    {
        result = fvm_object_get(context, node, type == FVM_XML_TEXT ? "nodeValue" : "nodeName", &text);
    }
    FVM_Object *copy = 0;
    if (result == FVM_OK)
    {
        result = make_node(context, node->prototype, edge(data, "nodePrototype"), type, text, &copy);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *original_attributes = edge(node, "attributes");
    FVM_Object *new_attributes = edge(copy, "attributes");
    if (original_attributes && new_attributes)
    {
        new_attributes->properties = original_attributes->properties;
        for (Properties::const_iterator i = original_attributes->properties.begin(); i != original_attributes->properties.end(); ++i)
        {
            if (name_binding(*original_attributes, i->first))
            {
                new_attributes->attributes[i->first] = FVM_XML_NAME_BINDING;
            }
        }
    }
    if (type == FVM_XML_TEXT)
    {
        const Properties::const_iterator mark = data->properties.find(FVM_XML_CDATA_MARK);
        if (mark != data->properties.end())
        {
            state(context, copy)->properties[FVM_XML_CDATA_MARK] = mark->second;
        }
    }
    if (type == FVM_XML_INSTRUCTION)
    {
        FVM_Object *copy_data = state(context, copy);
        copy_data->properties[FVM_XML_INSTRUCTION_DATA] = data->properties.find(FVM_XML_INSTRUCTION_DATA)->second;
        const Properties::const_iterator head = data->properties.find(FVM_XML_INSTRUCTION_HEAD);
        if (head != data->properties.end())
        {
            copy_data->properties[FVM_XML_INSTRUCTION_HEAD] = head->second;
        }
    }
    if (type == FVM_XML_DOCUMENT)
    {
        const char *const fields[] = {"ignoreWhite", "xmlDecl", "docTypeDecl", "status"};
        for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
        {
            const Properties::const_iterator value = node->properties.find(fields[i]);
            if (value != node->properties.end())
            {
                copy->properties[fields[i]] = value->second;
            }
        }
    }
    if (deep)
    {
        FVM_Object *copy_data = state(context, copy);
        const Slots snapshot = data->indexed;
        for (unsigned long i = 0; i < snapshot.size(); ++i)
        {
            const Slots::const_iterator child = snapshot.find(i);
            FVM_Object *descendant = 0;
            if (child == snapshot.end() || child->second.type != FVM_VALUE_OBJECT)
            {
                return FVM_INVALID_ARGUMENT;
            }
            result = clone_node(context, child->second.object, true, &descendant, work, depth + 1);
            if (result == FVM_OK)
            {
                result = append_new(copy, copy_data, descendant, state(context, descendant));
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    *out = copy;
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result stage_ids(FVM_Context *context, FVM_Object *document, FVM_Object *staged, FVM_Object *&map,
    Properties &entries)
{
    map = 0;
    if (context->swf_loaded && context->swf_info.version < 8)
    {
        return FVM_OK;
    }
    map = edge(document, "idMap");
    if (!map || map->owner != context || map->resource_kind != FVM_RESOURCE_PLAIN_OBJECT || state(context, map))
    {
        const FVM_Result result = fvm_object_create(context, &map);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    entries = map->properties;
    FVM_ExecutionWorkScope work(context);
    return visit_ids(context, staged, entries, 0, work);
}
}
