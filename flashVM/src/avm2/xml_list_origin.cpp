/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep the origin of direct XML child selections and extend them through indexed assignment.
 * RU: Хранить источник прямых выборок детей XML и расширять их присваиванием по индексу.
 */
#include "xml_edit.hpp"
#include "xml_value.hpp"
#include "activation.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using fvm_xml::object;
using fvm_xml::Slots;
typedef fvm_detail::vector<FVM_Value> Values; /* [GC:] Caller-rooted children prepared for publication. */
const char Source[] = "selectionSource"; /* [GC:] Original XML value or XMLList. */
const char Local[] = "selectionLocal"; /* Managed local name. */
const char Uri[] = "selectionUri"; /* Managed URI or wildcard. */


/* [GC:] EN: Borrow the unique target element of the rooted selection source.
 * RU: Заимствовать единственный целевой элемент удерживаемого источника выборки. */
FVM_Object *origin_node(FVM_Object &source)
{
    FVM_Object *item = &source;
    if (source.resource_kind == FVM_RESOURCE_AVM2_XML_LIST)
    {
        if (source.indexed.size() != 1)
        {
            return 0;
        }
        item = source.indexed.begin()->second.object;
    }
    FVM_Object *node = xml_node(*item);
    FVM_Object *data = fvm_xml::state(source.owner, node);
    return data && fvm_xml::kind(data) == FVM_XML_ELEMENT ? node : 0;
}


/* [GC:] EN: Prepare an element named by the selection containing literal text, without parsing it.
 * RU: Подготовить элемент с именем выборки и буквальным текстом без его разбора. */
FVM_Result named_text(FVM_Object &parent, const XmlName &name, const FVM_Value &text, Values &incoming)
{
    FVM_Value item;
    FVM_Result result = xml_make_edit_element(parent, name, item);
    if (result != FVM_OK)
    {
        return result;
    }
    incoming.push_back(item);
    if (fvm_value_string_size(&text))
    {
        FVM_Object *child = 0;
        FVM_Context *context = parent.owner;
        result = fvm_xml::make_node(context, 0, 0, FVM_XML_TEXT, text, &child);
        if (result == FVM_OK)
        {
            result = fvm_xml::append_new(item.object, fvm_xml::state(context, item.object),
                                         child, fvm_xml::state(context, child));
        }
    }
    return result;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_set_list_origin(FVM_Object &list, FVM_Object &source, const XmlName &name)
{
    FVM_NativeCallGuard guard(list.owner);
    FVM_ObjectRootScope root(list.owner, &list);
    FVM_Value local = name.local;
    FVM_Value uri = name.uri;
    FVM_Result result = fvm_native_result(list.owner, FVM_OK, &local);
    result = fvm_native_result(list.owner, result, &uri);
    if (result == FVM_OK)
    {
        list.properties[Local] = local;
        list.properties[Uri] = uri;
        list.properties[Source] = object(&source);
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::append_selected(FVM_Object &list, const FVM_Value &assigned)
{
    FVM_Object *source = fvm_xml::edge(&list, Source);
    if (!source)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *parent = origin_node(*source);
    if (!parent)
    {
        return FVM_OK;
    }
    FVM_Context *context = list.owner;
    FVM_NativeCallGuard guard(context);
    FVM_ObjectRootScope root(context, parent);
    const size_t count = list.indexed.size();
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    Values incoming;
    FVM_ValueVectorRootScope roots(context, incoming);
    FVM_Result result = FVM_OK;
    if (xml_value(context, assigned) &&
        (assigned.object->resource_kind == FVM_RESOURCE_AVM2_XML_LIST ||
         (xml_node(*assigned.object) && fvm_xml::kind(fvm_xml::state(context, xml_node(*assigned.object))) != FVM_XML_TEXT)))
    {
        result = xml_prepare_children(*assigned.object, *parent, false, work, incoming);
    }
    else
    {
        FVM_Value text;
        result = attribute_text(assigned, text);
        if (result != FVM_OK || list.indexed.size() != count || origin_node(*source) != parent)
        {
            return result;
        }
        XmlName name = XmlName();
        name.local = list.properties.find(Local)->second;
        name.uri = list.properties.find(Uri)->second;
        result = named_text(*parent, name, text, incoming);
    }
    if (result != FVM_OK || incoming.empty())
    {
        return result;
    }
    const Slots &children = fvm_xml::state(context, parent)->indexed;
    size_t position = children.size();
    if (count)
    {
        FVM_Object *last = xml_node(*list.indexed.find(count - 1)->second.object);
        for (Slots::const_iterator i = children.begin(); i != children.end(); ++i)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (i->second.object == last)
            {
                position = i->first + 1;
                break;
            }
        }
    }
    Slots replacement = list.indexed;
    for (size_t i = 0; i < incoming.size(); ++i)
    {
        FVM_Object *item = 0;
        result = xml_wrap_node(context, incoming[i].object, item);
        if (result == FVM_OK)
        {
            result = xml_push_child(replacement, object(item));
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    result = xml_splice_children(*parent, position, false, incoming, work);
    if (result == FVM_OK)
    {
        list.indexed.swap(replacement);
    }
    return result;
}
}
