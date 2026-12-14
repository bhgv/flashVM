/* Copyright (c) 2026 bhgv
 * [GC:] EN: Update unqualified E4X attributes on an XML element.
 * RU: Изменять неквалифицированные атрибуты E4X элемента XML.
 */
#include "xml_value.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstdio>
#include <cstring>

#define FVM_AVM2_XML_AMBIGUOUS_TARGET 1089U /* Assignment expects one item. / Запись ожидает один элемент. */

namespace fvm_avm2
{
namespace
{


const unsigned int PrefixAttempts = 1024; /* Bound prefix generation on a conflicting tree. */
const char XmlUri[] = "http://www.w3.org/XML/1998/namespace"; /* Reserved scope for xml attributes. */
const char XmlnsUri[] = "http://www.w3.org/2000/xmlns/"; /* Declaration attributes are internal. */


/* [GC:] EN: Choose an existing prefix for the requested URI or stage a fresh local declaration.
 * RU: Выбрать имеющийся префикс URI или подготовить новое локальное объявление. */
FVM_Result attribute_key(FVM_Object &node, const XmlName &name, fvm_xml::Properties &attributes,
                         FVM_ExecutionWorkScope &work, fvm_detail::string &key)
{
    const size_t local_size = fvm_value_string_size(&name.local);
    if (!fvm_value_string_size(&name.uri))
    {
        key = fvm_detail::string(name.local.string, local_size);
        return FVM_OK;
    }
    FVM_Value prefix;
    if (core_name(name.uri, XmlUri))
    {
        fvm_value_string(&prefix, "xml");
    }
    else
    {
        const FVM_Result found = fvm_xml::namespace_value(node.owner, &node, name.uri, true, &prefix);
        if (found != FVM_OK)
        {
            return found;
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
                char declaration[sizeof(generated) + 6];
                std::memcpy(declaration, "xmlns:", 6);
                std::memcpy(declaration + 6, generated, width);
                FVM_Value uri = name.uri;
                const FVM_Result copied = fvm_native_result(node.owner, FVM_OK, &uri);
                if (copied != FVM_OK)
                {
                    return copied;
                }
                attributes[fvm_detail::string(declaration, 6 + width)] = uri;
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
        text = *assigned;
        const FVM_Result result = frame_.coerce_operand(text, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        if (fvm_value_string_size(&text) > FVM_XML_MAX_BYTES)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    fvm_xml::Properties &live = fvm_xml::edge(node, "attributes")->properties;
    fvm_xml::Properties staged;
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
            if (assigned && !changed)
            {
                staged[i->first] = text;
            }
            changed = true;
        }
    }
    if (assigned && !changed)
    {
        fvm_detail::string key;
        const FVM_Result result = attribute_key(*node, name, staged, frame_.script_.work, key);
        if (result != FVM_OK)
        {
            return result;
        }
        staged[key] = text;
        changed = true;
    }
    if (staged.size() > FVM_XML_MAX_NODES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (changed)
    {
        live.swap(staged);
    }
    return FVM_OK;
}
}
