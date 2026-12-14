/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve and extend XML selections through their retained direct origin.
 * RU: Разрешать и расширять выборки XML через сохранённый прямой источник.
 */
#include "xml_edit.hpp"
#include "xml_value.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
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
const char Uris[] = "selectionUris"; /* [GC:] Additional managed namespace URIs. */
const char Attribute[] = "selectionAttribute"; /* Whether the selected name addresses an attribute. */
const unsigned int AmbiguousXmlOrigin = 1089U; /* Creating a named child requires one parent. */


/* [GC:] EN: Hold the endpoint and any detached chain until the requested write is ready to publish.
 * RU: Удерживать конечный узел и отделённую цепочку до готовности запрошенной записи. */
struct Target
{
    FVM_Object *node; /* Last resolved element or null for a missing or ambiguous origin. */
    FVM_Object *multiple; /* [GC:] Existing candidates a later selection can narrow. */
    FVM_Object *anchor; /* Existing parent that will receive the first missing element. */
    FVM_Value graft; /* [GC:] First staged node, retained by the caller's root vector. */


    /* EN: Prepare an unresolved target without a pending insertion.
     * RU: Подготовить неразрешённую цель без отложенной вставки. */
    Target() : node(0), multiple(0), anchor(0)
    {
        fvm_value_undefined(&graft);
    }
};


/* [GC:] EN: Read the rooted selection's origin and borrowed qualified name.
 * RU: Прочитать источник удерживаемой выборки и заимствовать его полное имя. */
FVM_Object *origin(FVM_Object &list, XmlName &name)
{
    FVM_Object *source = fvm_xml::edge(&list, Source);
    if (source)
    {
        name = XmlName();
        name.local = list.properties.find(Local)->second;
        name.uri = list.properties.find(Uri)->second;
        name.alternates = fvm_xml::edge(&list, Uris);
        name.attribute = list.properties.find(Attribute)->second.boolean != 0;
    }
    return source;
}


/* [GC:] EN: Read matching children across existing candidates without creating a child on several parents.
 * RU: Найти подходящих детей существующих кандидатов без создания ребёнка у нескольких родителей. */
FVM_Result narrow(FVM_Object &source, const XmlName &name, Target &target, Values &retained,
                  FVM_ExecutionWorkScope &work)
{
    FVM_Value selected;
    const FVM_Result result = xml_select(source, name, false, work, selected);
    if (result != FVM_OK)
    {
        return result;
    }
    const Slots &entries = selected.object->indexed;
    if (entries.empty())
    {
        return raise_error(source.owner, NativeTypeError, "XML selection creation requires one source element",
                           AmbiguousXmlOrigin);
    }
    retained.push_back(selected);
    target.node = entries.size() == 1 ? xml_node(*entries.begin()->second.object) : 0;
    target.multiple = entries.size() == 1 ? 0 : selected.object;
    return FVM_OK;
}


/* [GC:] EN: Resolve a unique existing or named missing element under a bounded origin chain.
 * RU: Найти единственный существующий или недостающий именованный элемент в ограниченной цепочке. */
FVM_Result resolve(FVM_Object &value, Target &target, Values &retained, FVM_ExecutionWorkScope &work, unsigned depth)
{
    if (depth >= FVM_XML_MAX_DEPTH)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result result = work.step();
    if (result != FVM_OK)
    {
        return result;
    }
    if (value.resource_kind != FVM_RESOURCE_AVM2_XML_LIST || !value.indexed.empty())
    {
        if (value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST && value.indexed.size() != 1)
        {
            target.multiple = &value;
            return FVM_OK;
        }
        FVM_Object &item = value.resource_kind == FVM_RESOURCE_AVM2_XML ? value : *value.indexed.begin()->second.object;
        FVM_Object *node = xml_node(item);
        FVM_Object *data = fvm_xml::state(value.owner, node);
        target.node = data && fvm_xml::kind(data) == FVM_XML_ELEMENT ? node : 0;
        return FVM_OK;
    }
    XmlName name;
    FVM_Object *source = origin(value, name);
    if (!source || name.attribute || !xml_local_name(name.local))
    {
        target.node = 0;
        target.multiple = 0;
        return FVM_OK;
    }
    result = resolve(*source, target, retained, work, depth + 1);
    if (result != FVM_OK)
    {
        return result;
    }
    if (target.multiple)
    {
        return narrow(*target.multiple, name, target, retained, work);
    }
    if (!target.node)
    {
        return FVM_OK;
    }
    FVM_Object *parent = target.node;
    FVM_Object *data = fvm_xml::state(value.owner, parent);
    target.node = 0;
    for (Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
    {
        result = work.step();
        bool matches = false;
        if (result == FVM_OK)
        {
            result = xml_child_matches(*i->second.object, name, work, matches);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (matches)
        {
            if (target.node)
            {
                FVM_Object *wrapper = 0;
                result = xml_wrap_node(value.owner, parent, wrapper);
                return result == FVM_OK ? narrow(*wrapper, name, target, retained, work) : result;
            }
            target.node = i->second.object;
        }
    }
    if (target.node)
    {
        return FVM_OK;
    }
    FVM_Value child;
    result = xml_make_edit_element(*parent, name, child);
    if (result != FVM_OK)
    {
        return result;
    }
    retained.push_back(child);
    target.node = child.object;
    if (target.anchor)
    {
        return fvm_xml::append_new(parent, data, child.object, fvm_xml::state(value.owner, child.object));
    }
    target.anchor = parent;
    target.graft = child;
    return FVM_OK;
}


/* [GC:] EN: Resolve an append and use the final selected item's live parent when it belongs
 * to one of several source candidates. Keep the existing empty-selection ambiguity rule.
 * RU: При дописывании выбрать живого родителя последней записи, если он среди источников.
 * Для пустой выборки сохранить прежнюю проверку неоднозначности. */
FVM_Result resolve_append(FVM_Object &list, FVM_Object &source, Target &target, Values &retained,
                          FVM_ExecutionWorkScope &work)
{
    FVM_Result result = resolve(source, target, retained, work, 0);
    if (result != FVM_OK || !target.multiple || list.indexed.empty())
    {
        return result;
    }
    FVM_Object &last = *list.indexed.find(list.indexed.size() - 1)->second.object;
    FVM_Object *node = xml_node(last);
    FVM_Object *parent = node ? fvm_xml::edge(fvm_xml::state(list.owner, node), "parent") : xml_attribute_owner(last);
    if (!parent)
    {
        return FVM_OK;
    }
    const Slots &candidates = target.multiple->indexed;
    for (Slots::const_iterator i = candidates.begin(); i != candidates.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (xml_node(*i->second.object) == parent)
        {
            target.node = parent;
            target.multiple = 0;
            break;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Attach the staged chain as one edit after its endpoint and wrappers are ready.
 * RU: Присоединить подготовленную цепочку одной операцией после готовности узла и обёрток. */
FVM_Result publish(Target &target, FVM_ExecutionWorkScope &work)
{
    if (!target.anchor)
    {
        return FVM_OK;
    }
    const size_t position = fvm_xml::state(target.anchor->owner, target.anchor)->indexed.size();
    Values branch;
    branch.push_back(target.graft);
    return xml_splice_children(*target.anchor, position, false, branch, work);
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
        if (name.alternates)
        {
            list.properties[Uris] = object(name.alternates);
        }
        fvm_value_boolean(&list.properties[Attribute], name.attribute);
        list.properties[Source] = object(&source);
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::append_selected(FVM_Object &list, const FVM_Value &assigned)
{
    XmlName name;
    FVM_Object *source = origin(list, name);
    if (!source)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Context *context = list.owner;
    FVM_NativeCallGuard guard(context);
    const size_t count = list.indexed.size();
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    Values retained;
    FVM_ValueVectorRootScope retained_roots(context, retained);
    Target target;
    FVM_Result result = resolve_append(list, *source, target, retained, work);
    if (result != FVM_OK || !target.node)
    {
        return result;
    }
    const bool xml = xml_value(context, assigned);
    const bool convert = name.attribute || !xml;
    FVM_Value text;
    if (convert)
    {
        result = attribute_text(assigned, text);
        if (result != FVM_OK || list.indexed.size() != count)
        {
            return result;
        }
        if (!xml && assigned.type == FVM_VALUE_OBJECT)
        {
            // EN: Guest coercion may have changed the origin before any tree edit was published.
            // RU: Гостевое преобразование могло изменить источник до публикации правки дерева.
            target = Target();
            result = resolve_append(list, *source, target, retained, work);
            if (result != FVM_OK || !target.node)
            {
                return result;
            }
        }
    }
    FVM_Object *parent = target.node;
    FVM_ObjectRootScope root(context, parent);
    Slots replacement = list.indexed;
    if (name.attribute)
    {
        result = xml_append_attribute(replacement, *parent, name, text, work);
        if (result == FVM_OK && replacement.size() != count)
        {
            result = publish(target, work);
            if (result == FVM_OK)
            {
                list.indexed.swap(replacement);
            }
        }
        return result;
    }
    Values incoming;
    FVM_ValueVectorRootScope roots(context, incoming);
    FVM_Object *node = xml ? xml_node(*assigned.object) : 0;
    if (xml && (assigned.object->resource_kind == FVM_RESOURCE_AVM2_XML_LIST ||
        (node && fvm_xml::kind(fvm_xml::state(context, node)) != FVM_XML_TEXT) || core_name(name.local, "*")))
    {
        result = xml_prepare_children(*assigned.object, *parent, target.anchor != 0, work, incoming);
    }
    else if (core_name(name.local, "*"))
    {
        FVM_Value parsed;
        result = construct(NativeXml, 1, &text, false, parsed);
        if (result == FVM_OK)
        {
            result = xml_prepare_children(*parsed.object, *parent, false, work, incoming);
        }
    }
    else
    {
        if (xml)
        {
            result = attribute_text(assigned, text);
        }
        if (result == FVM_OK)
        {
            result = named_text(*parent, name, text, incoming);
        }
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
        result = publish(target, work);
    }
    if (result == FVM_OK)
    {
        list.indexed.swap(replacement);
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::write_empty_selection(FVM_Object &list, const XmlName &name,
                                               const FVM_Value &assigned, FVM_Value &out)
{
    FVM_Context *context = list.owner;
    FVM_NativeCallGuard guard(context);
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    Values retained;
    FVM_ValueVectorRootScope roots(context, retained);
    Target target;
    FVM_Result result = resolve(list, target, retained, work, 0);
    if (result != FVM_OK || !target.node)
    {
        return result;
    }
    FVM_Value source = assigned;
    if (!xml_value(context, assigned) && assigned.type == FVM_VALUE_OBJECT)
    {
        result = attribute_text(assigned, source);
        if (result != FVM_OK || !list.indexed.empty())
        {
            return result;
        }
        target = Target();
        result = resolve(list, target, retained, work, 0);
        if (result != FVM_OK || !target.node)
        {
            return result;
        }
    }
    FVM_Object *item = 0;
    result = xml_wrap_node(context, target.node, item);
    FVM_ObjectRootScope root(context, item);
    Slots replacement;
    if (result == FVM_OK)
    {
        result = xml_push_child(replacement, object(item));
    }
    if (result == FVM_OK)
    {
        result = update_selection(*item, name, &source, out);
    }
    if (result == FVM_OK)
    {
        result = publish(target, work);
    }
    if (result == FVM_OK)
    {
        list.indexed.swap(replacement);
    }
    return result;
}
}
