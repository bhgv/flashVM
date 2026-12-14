/* Copyright (c) 2026 bhgv
 * [GC:] EN: Remove named attributes or children across an XMLList as one staged mutation.
 * RU: Удалять по имени атрибуты или детей XMLList единым подготовленным изменением.
 */
#include "xml_edit.hpp"
#include "xml_value.hpp"

namespace fvm_avm2
{
namespace
{
/* [GC:] EN: Stage remaining fields or children of one list element; the list roots the node.
 * RU: Подготовить оставшиеся атрибуты или детей одного элемента, удерживаемого списком. */
struct Removal
{
    FVM_Object *node; /* Borrowed element tree node. */
    FVM_Object *data; /* Borrowed state with original children. */
    fvm_xml::Properties fields; /* Candidate map of retained attributes and namespace declarations. */
    fvm_xml::Slots children; /* Candidate list of retained direct children. */
    fvm_xml::ChildArrayUpdate view; /* Staged AVM1 childNodes view, where present. */


    /* EN: Initialize an unused staging entry. / RU: Инициализировать свободную запись. */
    Removal() : node(0), data(0), view(0, fvm_xml::Slots())
    {
    }


    /* EN: Prepare empty staging for owner and its private state.
     * RU: Подготовить пустые данные для owner и его закрытого состояния. */
    Removal(FVM_Object *owner, FVM_Object *state) : node(owner), data(state), view(0, fvm_xml::Slots())
    {
    }
};


/* EN: Copy nonmatching attributes from edit's node under the shared work budget.
 * RU: Скопировать неподходящие атрибуты узла edit в пределах общего бюджета. */
FVM_Result retain_attributes(Removal &edit, const XmlName &name, FVM_ExecutionWorkScope &work)
{
    const fvm_xml::Properties &original = fvm_xml::edge(edit.node, "attributes")->properties;
    for (fvm_xml::Properties::const_iterator i = original.begin(); i != original.end(); ++i)
    {
        FVM_Result result = work.step();
        bool matches = false;
        if (result == FVM_OK && !xml_namespace_declaration(i->first.c_str(), i->first.size()))
        {
            result = match_xml_name(*edit.node, i->first.c_str(), i->first.size(), name, work, matches);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!matches)
        {
            edit.fields[i->first] = i->second;
        }
    }
    return FVM_OK;
}


/* EN: Copy nonmatching children in order and prepare the related childNodes array.
 * RU: Скопировать неподходящих детей по порядку и подготовить связанный массив childNodes. */
FVM_Result retain_children(Removal &edit, const XmlName &name, FVM_ExecutionWorkScope &work)
{
    const fvm_xml::Slots &original = edit.data->indexed;
    for (fvm_xml::Slots::const_iterator i = original.begin(); i != original.end(); ++i)
    {
        FVM_Result result = work.step();
        bool matches = false;
        if (result == FVM_OK)
        {
            result = xml_child_matches(*i->second.object, name, work, matches);
        }
        if (result == FVM_OK && !matches)
        {
            result = xml_push_child(edit.children, i->second);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    edit.view = fvm_xml::ChildArrayUpdate(edit.data, edit.children);
    return FVM_OK;
}
}


/* [GC:] EN/RU: See xml_edit.hpp. / См. xml_edit.hpp. */
FVM_Result xml_delete_named(FVM_Object &value, const XmlName &name, FVM_ExecutionWorkScope &work)
{
    fvm_detail::vector<Removal> edits;
    fvm_detail::map<size_t, bool> seen;
    for (fvm_xml::Slots::const_iterator i = value.indexed.begin(); i != value.indexed.end(); ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *node = xml_node(*i->second.object);
        FVM_Object *data = fvm_xml::state(value.owner, node);
        const size_t key = reinterpret_cast<size_t>(node);
        if (data && fvm_xml::kind(data) == FVM_XML_ELEMENT && seen.find(key) == seen.end())
        {
            seen[key] = true;
            edits.push_back(Removal(node, data));
            result = name.attribute ? retain_attributes(edits.back(), name, work) : retain_children(edits.back(), name, work);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    for (size_t i = 0; i < edits.size(); ++i)
    {
        Removal &edit = edits[i];
        if (name.attribute)
        {
            fvm_xml::edge(edit.node, "attributes")->properties.swap(edit.fields);
            xml_sync_attributes(*edit.node);
        }
        else if (edit.children.size() != edit.data->indexed.size())
        {
            xml_publish_children(*edit.node, *edit.data, edit.children, edit.view);
        }
    }
    return FVM_OK;
}
}
