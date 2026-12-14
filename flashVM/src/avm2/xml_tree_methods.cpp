/* Copyright (c) 2026 bhgv
 * EN: Inspect E4X node identity and parent/child position in the retained tree.
 * RU: Определять вид и положение узла E4X в удерживаемом дереве.
 */
#include "xml_value.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/execution_work_scope.hpp"
#include "../standard/xml/xml_internal.hpp"


namespace fvm_avm2
{
namespace
{


/* EN: Borrow the logical parent of item. A parser document is an internal container.
 * RU: Заимствовать логического родителя item. Документ парсера служит внутренним контейнером. */
FVM_Object *parent(FVM_Object &item)
{
    FVM_Object *data = fvm_xml::state(item.owner, xml_node(item));
    if (!data)
    {
        return xml_attribute_owner(item);
    }
    FVM_Object *node = fvm_xml::edge(data, "parent");
    FVM_Object *parent_data = fvm_xml::state(item.owner, node);
    return parent_data && fvm_xml::kind(parent_data) == FVM_XML_ELEMENT ? node : 0;
}


/* [GC:] EN: Return the unique common parent of value, or undefined.
 * RU: Вернуть общего родителя value или undefined, когда общего родителя нет. */
FVM_Result read_parent(FVM_Object &value, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Object *node = 0;
    fvm_value_undefined(&out);
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        node = parent(value);
    }
    else if (!value.indexed.empty())
    {
        node = parent(*value.indexed.begin()->second.object);
        for (fvm_xml::Slots::const_iterator i = value.indexed.begin(); node && i != value.indexed.end(); ++i)
        {
            const FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (parent(*i->second.object) != node)
            {
                return FVM_OK;
            }
        }
    }
    if (!node)
    {
        return FVM_OK;
    }
    FVM_Object *wrapper = 0;
    const FVM_Result result = xml_wrap_node(value.owner, node, wrapper);
    if (result == FVM_OK)
    {
        out = fvm_xml::object(wrapper);
    }
    return result;
}


/* EN: Scan the parent's ordered children for the item and expose its ordinal.
 * RU: Найти item в упорядоченных детях родителя и вернуть позицию. */
FVM_Result child_index(FVM_Object &item, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    fvm_value_number(&out, -1);
    FVM_Object *node = xml_node(item);
    FVM_Object *data = fvm_xml::state(item.owner, parent(item));
    if (data)
    {
        for (fvm_xml::Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
        {
            const FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (i->second.object == node)
            {
                fvm_value_number(&out, i->first);
                break;
            }
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_tree_call(FVM_Object &value, const FVM_Value &name, size_t count,
                         FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const bool copy = core_name(name, "copy");
    const bool normalize = core_name(name, "normalize");
    const bool get_parent = core_name(name, "parent");
    const bool kind = core_name(name, "nodeKind");
    const bool index = core_name(name, "childIndex");
    const bool simple = core_name(name, "hasSimpleContent");
    const bool complex = core_name(name, "hasComplexContent");
    if (!copy && !normalize && !get_parent && !kind && !index && !simple && !complex)
    {
        return FVM_NOT_FOUND;
    }
    if (count)
    {
        return raise_error(value.owner, NativeArgumentError, "XML inspection method takes no arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (copy)
    {
        return xml_copy(value, work, out);
    }
    if (normalize)
    {
        return xml_normalize(value, work, out);
    }
    if (get_parent)
    {
        return read_parent(value, work, out);
    }
    if (simple || complex)
    {
        bool content = false;
        const FVM_Result result = xml_complex_content(value, work, content);
        if (result == FVM_OK)
        {
            bool special = false;
            if (value.resource_kind == FVM_RESOURCE_AVM2_XML || value.indexed.size() == 1)
            {
                FVM_Object &item = value.resource_kind == FVM_RESOURCE_AVM2_XML ?
                    value : *value.indexed.begin()->second.object;
                FVM_Object *data = fvm_xml::state(value.owner, xml_node(item));
                special = data && (fvm_xml::kind(data) == FVM_XML_COMMENT || fvm_xml::kind(data) == FVM_XML_INSTRUCTION);
            }
            fvm_value_boolean(&out, !special && complex == content);
        }
        return result;
    }
    FVM_Object *item = &value;
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST)
    {
        if (value.indexed.size() != 1)
        {
            return raise_error(value.owner, NativeTypeError, "XML method requires one XMLList item",
                               FVM_AVM2_XML_SINGLE_ITEM_ERROR);
        }
        item = value.indexed.begin()->second.object;
    }
    if (index)
    {
        return child_index(*item, work, out);
    }
    FVM_Object *data = fvm_xml::state(value.owner, xml_node(*item));
    const unsigned int type = data ? fvm_xml::kind(data) : FVM_XML_DOCUMENT;
    const char *label = type == FVM_XML_ELEMENT ? "element" : type == FVM_XML_TEXT ? "text" :
        type == FVM_XML_COMMENT ? "comment" : type == FVM_XML_INSTRUCTION ? "processing-instruction" : "attribute";
    return fvm_value_string(&out, label);
}
}
