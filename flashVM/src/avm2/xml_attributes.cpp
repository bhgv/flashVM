/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert values and update named E4X attributes on an XML element.
 * RU: Преобразовывать значения и изменять именованные атрибуты E4X элемента XML.
 */
#include "xml_value.hpp"
#include "xml_edit.hpp"
#include "xml_notification.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_compare.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstdio>
#include <cstring>

#define FVM_AVM2_XML_AMBIGUOUS_TARGET 1089U /* Assignment expects one item. / Запись ожидает один элемент. */

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Keep a counted attribute name and its text managed until after publication.
 * RU: Удержать длину имени атрибута и его текст до завершения публикации. */
FVM_Result stage_attribute_event(FVM_Context *context, const fvm_detail::string &key,
                                 const char *command, const FVM_Value &text,
                                 fvm_detail::vector<FVM_Value> &events)
{
    FVM_Value name;
    FVM_Result result = fvm_value_string_bytes(&name, key.c_str(), key.size());
    result = fvm_native_result(context, result, &name);
    if (result == FVM_OK)
    {
        FVM_Value operation;
        fvm_value_string(&operation, command);
        events.push_back(operation);
        events.push_back(name);
        events.push_back(text);
    }
    return result;
}


const unsigned int PrefixAttempts = 1024; /* Bound prefix generation on a conflicting tree. */
const char XmlUri[] = "http://www.w3.org/XML/1998/namespace"; /* Reserved scope for xml attributes. */
const char XmlnsUri[] = "http://www.w3.org/2000/xmlns/"; /* Declaration attributes are internal. */


/* [GC:] EN: Store a counted prefix binding in the candidate declaration map.
 * RU: Записать объявление префикса заданной длины в подготавливаемую карту. */
FVM_Result bind_prefix(FVM_Object &node, const FVM_Value &prefix, FVM_Value uri, fvm_xml::Properties &attributes)
{
    const size_t width = fvm_value_string_size(&prefix);
    const size_t lead = sizeof("xmlns:") - 1;
    fvm_detail::vector<char> declaration(lead + width);
    std::memcpy(declaration.begin(), "xmlns:", lead);
    std::memcpy(declaration.begin() + lead, prefix.string, width);
    const FVM_Result result = fvm_native_result(node.owner, FVM_OK, &uri);
    if (result == FVM_OK)
    {
        attributes[fvm_detail::string(declaration.begin(), declaration.size())] = uri;
    }
    return result;
}
}


/* [GC:] EN/RU: See xml_edit.hpp. / См. xml_edit.hpp. */
FVM_Result xml_stage_attribute_key(FVM_Object &node, const XmlName &name, const FVM_Value *preferred,
                                   fvm_xml::Properties &attributes, FVM_ExecutionWorkScope &work,
                                   fvm_detail::string &key)
{
    const size_t local_size = fvm_value_string_size(&name.local);
    if (!xml_local_name(name.local) || core_name(name.local, "xmlns") || core_name(name.uri, XmlnsUri))
    {
        return FVM_UNSUPPORTED;
    }
    if (!fvm_value_string_size(&name.uri))
    {
        key = fvm_detail::string(name.local.string, local_size);
        return FVM_OK;
    }
    FVM_Value prefix;
    fvm_value_undefined(&prefix);
    if (core_name(name.uri, XmlUri))
    {
        fvm_value_string(&prefix, "xml");
    }
    else
    {
        if (preferred && xml_local_name(*preferred) && !core_name(*preferred, "xml") && !core_name(*preferred, "xmlns"))
        {
            FVM_Value existing;
            FVM_Result result = xml_namespace_uri(node, preferred->string, fvm_value_string_size(preferred), true, work, existing);
            if (result == FVM_OK && (existing.type == FVM_VALUE_NULL || fvm_values_strict_equal(existing, name.uri)))
            {
                prefix = *preferred;
                if (existing.type == FVM_VALUE_NULL)
                {
                    result = bind_prefix(node, prefix, name.uri, attributes);
                }
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (!fvm_value_string_size(&prefix))
        {
            const FVM_Result found = fvm_xml::namespace_value(node.owner, &node, name.uri, true, &prefix);
            if (found != FVM_OK)
            {
                return found;
            }
        }
    }
    char generated[32];
    size_t width = fvm_value_string_size(&prefix);
    if (!width)
    {
        for (unsigned int attempt = 0; attempt < PrefixAttempts; ++attempt)
        {
            const int length = std::sprintf(generated, "ns%u", attempt);
            FVM_Value existing;
            const FVM_Result found = xml_namespace_uri(node, generated, static_cast<size_t>(length), true, work, existing);
            if (found != FVM_OK)
            {
                return found;
            }
            if (existing.type == FVM_VALUE_NULL)
            {
                width = static_cast<size_t>(length);
                fvm_value_string_bytes(&prefix, generated, width);
                const FVM_Result copied = bind_prefix(node, prefix, name.uri, attributes);
                if (copied != FVM_OK)
                {
                    return copied;
                }
                break;
            }
        }
        if (!width)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    fvm_detail::vector<char> spelling(width + 1 + local_size);
    std::memcpy(spelling.begin(), prefix.string, width);
    spelling[width] = ':';
    std::memcpy(spelling.begin() + width + 1, name.local.string, local_size);
    key = fvm_detail::string(spelling.begin(), spelling.size());
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::attribute_text(const FVM_Value &assigned, FVM_Value &text)
{
    FVM_Context *context = frame_.script_.context;
    FVM_NativeCallGuard guard(context);
    if (!xml_value(context, assigned) || assigned.object->resource_kind != FVM_RESOURCE_AVM2_XML_LIST)
    {
        text = assigned;
        FVM_Result result = frame_.coerce_operand(text, StringType, FVM_AVM2_NO_CLASS, true);
        if (result == FVM_OK && fvm_value_string_size(&text) > FVM_XML_MAX_BYTES)
        {
            return FVM_OUT_OF_MEMORY;
        }
        return fvm_native_result(context, result, &text);
    }
    fvm_detail::vector<char> joined;
    const fvm_xml::Slots &items = assigned.object->indexed;
    for (size_t i = 0; i < items.size(); ++i)
    {
        FVM_Value item = items.find(i)->second;
        FVM_Result result = frame_.script_.work.step();
        if (result == FVM_OK)
        {
            result = xml_format(*item.object, false, frame_.script_.work, item);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t size = fvm_value_string_size(&item);
        const size_t start = joined.size() + (i != 0 ? 1 : 0);
        if (start > FVM_XML_MAX_BYTES || size > FVM_XML_MAX_BYTES - start)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (i)
        {
            joined.push_back(' ');
        }
        joined.resize(start + size);
        if (size)
        {
            std::memcpy(joined.begin() + start, item.string, size);
        }
    }
    const FVM_Result result = fvm_value_string_bytes(&text, joined.empty() ? "" : joined.begin(), joined.size());
    return fvm_native_result(context, result, &text);
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::update_attribute(FVM_Object &value, const XmlName &name,
                                           const FVM_Value *assigned, FVM_Value &out)
{
    const bool wildcard = !assigned && core_name(name.local, "*");
    if ((!wildcard && (!xml_local_name(name.local) || core_name(name.local, "xmlns"))) || core_name(name.uri, XmlnsUri))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Context *context = value.owner;
    FVM_NativeCallGuard guard(context);
    FVM_Object *item = &value;
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST)
    {
        if (value.indexed.size() != 1)
        {
            return raise_error(context, NativeTypeError, "XML attribute update requires one target",
                               FVM_AVM2_XML_AMBIGUOUS_TARGET);
        }
        item = value.indexed.begin()->second.object;
    }
    FVM_Object *node = xml_node(*item);
    FVM_ObjectRootScope retained(context, node);
    FVM_Object *data = fvm_xml::state(context, node);
    if (!assigned)
    {
        fvm_value_boolean(&out, true);
    }
    if (!data || fvm_xml::kind(data) != FVM_XML_ELEMENT)
    {
        return FVM_OK;
    }
    FVM_Value text;
    if (assigned)
    {
        const FVM_Result result = attribute_text(*assigned, text);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_xml::Properties &live = fvm_xml::edge(node, "attributes")->properties;
    fvm_xml::Properties staged;
    fvm_detail::vector<FVM_Value> events;
    FVM_ValueVectorRootScope event_roots(context, events);
    const bool observed = xml_notifications_observed(*node);
    bool changed = false;
    for (fvm_xml::Properties::const_iterator i = live.begin(); i != live.end(); ++i)
    {
        FVM_Result result = frame_.script_.work.step();
        bool matches = false;
        if (result == FVM_OK && !xml_namespace_declaration(i->first.c_str(), i->first.size()))
        {
            result = match_xml_name(*node, i->first.c_str(), i->first.size(), name, frame_.script_.work, matches);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!matches)
        {
            staged[i->first] = i->second;
        }
        else
        {
            const bool replace = assigned && !changed;
            if (replace)
            {
                staged[i->first] = text;
            }
            if (observed)
            {
                result = stage_attribute_event(context, i->first, replace ? "attributeChanged" : "attributeRemoved",
                                               i->second, events);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            changed = true;
        }
    }
    if (assigned && !changed)
    {
        fvm_detail::string key;
        const FVM_Result result = xml_stage_attribute_key(*node, name, 0, staged, frame_.script_.work, key);
        if (result != FVM_OK)
        {
            return result;
        }
        staged[key] = text;
        if (observed)
        {
            const FVM_Result staged_event = stage_attribute_event(context, key, "attributeAdded", text, events);
            if (staged_event != FVM_OK)
            {
                return staged_event;
            }
        }
        changed = true;
    }
    if (staged.size() > FVM_XML_MAX_NODES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (changed)
    {
        live.swap(staged);
        xml_sync_attributes(*node);
    }
    for (size_t i = 0; i < events.size(); i += 3)
    {
        const FVM_Result result = notify(*node, events[i].string, events[i + 1], events[i + 2]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}
