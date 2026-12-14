/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain live E4X attribute identities above the shared XML attribute map.
 * RU: Хранить идентичность живых атрибутов E4X над общей картой атрибутов XML.
 */
#include "xml_value.hpp"
#include "xml_edit.hpp"
#include "xml_namespace_edit.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{
const char AttributeCache[] = "avm2Attributes"; /* [GC:] Per-element map from spelling to live wrapper. */
const char AttributeOwner[] = "attributeOwner"; /* [GC:] Attribute's owning element while attached. */
const char AttributeKey[] = "attributeKey"; /* Managed spelling used by indexed edits. */


/* [GC:] EN: Hold a rooted cached wrapper and its prepared managed spelling.
 * RU: Удержать кешированную обёртку и подготовленное управляемое написание. */
struct AttributeSpelling
{
    FVM_Object *wrapper; /* Borrowed from the original node's cache. */
    FVM_Value key;      /* Managed spelling retained by the native call. */
};


/* [GC:] EN: Return or create the cache rooted by node, without publishing any attribute entries.
 * RU: Вернуть или создать кеш, удерживаемый node, без публикации записей атрибутов. */
FVM_Result attribute_cache(FVM_Object &node, FVM_Object *&cache)
{
    cache = fvm_xml::edge(&node, AttributeCache);
    if (cache)
    {
        return FVM_OK;
    }
    const FVM_Result result = fvm_object_create(node.owner, &cache);
    if (result == FVM_OK)
    {
        node.properties[AttributeCache] = fvm_xml::object(cache);
    }
    return result;
}


/* [GC:] EN: Retain a counted spelling and update the expanded name of a rooted attribute.
 * RU: Сохранить написание заданной длины и обновить полное имя удерживаемого атрибута. */
FVM_Result save_name(FVM_Object &attribute, const XmlName &name, const fvm_detail::string &key)
{
    FVM_Value spelling, prefix;
    const char *separator = static_cast<const char *>(std::memchr(key.c_str(), ':', key.size()));
    fvm_value_string_bytes(&prefix, key.c_str(), separator ? static_cast<size_t>(separator - key.c_str()) : 0);
    FVM_Result result = fvm_value_string_bytes(&spelling, key.c_str(), key.size());
    result = fvm_native_result(attribute.owner, result, &spelling);
    if (result == FVM_OK)
    {
        result = xml_store_attribute_name(attribute, name, prefix);
    }
    if (result == FVM_OK)
    {
        attribute.properties[AttributeKey] = spelling;
    }
    return result;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_live_attribute(FVM_Object &node, const fvm_detail::string &key, const FVM_Value &text,
                              FVM_ExecutionWorkScope &work, FVM_Object *&out)
{
    FVM_Context *context = node.owner;
    FVM_NativeCallGuard guard(context);
    FVM_Object *cache = 0;
    FVM_Result result = attribute_cache(node, cache);
    if (result != FVM_OK)
    {
        return result;
    }
    const fvm_xml::Properties::const_iterator prior = cache->properties.find(key);
    if (prior != cache->properties.end())
    {
        out = prior->second.object;
        return FVM_OK;
    }
    FVM_Object *item = 0;
    result = xml_wrap_attribute(context, text, item);
    FVM_ObjectRootScope retained(context, item);
    if (result == FVM_OK)
    {
        result = xml_attribute_label(*item, node, key.c_str(), key.size(), work);
    }
    if (result == FVM_OK)
    {
        result = fvm_xml::store_text(context, item, AttributeKey, key.c_str(), key.size());
    }
    if (result == FVM_OK)
    {
        item->properties[AttributeOwner] = fvm_xml::object(&node);
        cache->properties[key] = fvm_xml::object(item);
        out = item;
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Object *xml_attribute_owner(const FVM_Object &attribute)
{
    return fvm_xml::edge(&attribute, AttributeOwner);
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
void xml_sync_attributes(FVM_Object &node)
{
    FVM_Object *cache = fvm_xml::edge(&node, AttributeCache);
    if (!cache)
    {
        return;
    }
    const fvm_xml::Properties &attributes = fvm_xml::edge(&node, "attributes")->properties;
    fvm_xml::Properties::iterator next = cache->properties.begin();
    while (next != cache->properties.end())
    {
        const fvm_xml::Properties::iterator current = next;
        ++next;
        FVM_Object &item = *current->second.object;
        const fvm_xml::Properties::const_iterator value = attributes.find(current->first);
        if (value == attributes.end())
        {
            item.properties.find(AttributeOwner)->second = fvm_xml::object(0);
            cache->properties.erase(current->first);
        }
        else
        {
            item.resource_result = value->second;
        }
    }
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
void xml_publish_attribute(FVM_Object &attribute, const FVM_Value *text)
{
    FVM_Object *node = xml_attribute_owner(attribute);
    if (node)
    {
        const FVM_Value &key = attribute.properties.find(AttributeKey)->second;
        const fvm_detail::string spelling(key.string, fvm_value_string_size(&key));
        fvm_xml::Properties &attributes = fvm_xml::edge(node, "attributes")->properties;
        if (text)
        {
            attributes.find(spelling)->second = *text;
        }
        else
        {
            attributes.erase(spelling);
            attribute.properties.find(AttributeOwner)->second = fvm_xml::object(0);
            fvm_xml::edge(node, AttributeCache)->properties.erase(spelling);
        }
    }
    if (text)
    {
        attribute.resource_result = *text;
    }
}


/* [GC:] EN/RU: See xml_namespace_edit.hpp. / См. xml_namespace_edit.hpp. */
FVM_Result xml_rekey_attribute_cache(FVM_Object &node, const XmlAttributeKeys &keys, FVM_Value prefix,
                                     FVM_ExecutionWorkScope &work)
{
    FVM_Object *owner = fvm_xml::edge(&node, AttributeCache);
    if (!owner || keys.empty())
    {
        return FVM_OK;
    }
    fvm_detail::vector<AttributeSpelling> names;
    fvm_xml::Properties cache;
    for (fvm_xml::Properties::const_iterator i = owner->properties.begin(); i != owner->properties.end(); ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const XmlAttributeKeys::const_iterator moved = keys.find(i->first);
        if (moved == keys.end())
        {
            cache[i->first] = i->second;
            continue;
        }
        const fvm_detail::string &key = moved->second;
        FVM_Value name;
        result = fvm_value_string_bytes(&name, key.c_str(), key.size());
        result = fvm_native_result(node.owner, result, &name);
        if (result != FVM_OK)
        {
            return result;
        }
        const AttributeSpelling spelling = {i->second.object, name};
        names.push_back(spelling);
        cache[key] = i->second;
    }
    for (size_t i = 0; i < names.size(); ++i)
    {
        names[i].wrapper->properties.find(AttributeKey)->second = names[i].key;
        xml_publish_attribute_prefix(*names[i].wrapper, prefix);
    }
    owner->properties.swap(cache);
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_rename_attribute(FVM_Object &attribute, const XmlName &name, const FVM_Value &prefix,
                                FVM_ExecutionWorkScope &work)
{
    FVM_Object *node = xml_attribute_owner(attribute);
    if (!node)
    {
        return xml_store_attribute_name(attribute, name, prefix);
    }
    FVM_NativeCallGuard guard(node->owner);
    FVM_ObjectRootScope root(node->owner, node);
    fvm_xml::Properties &fields = fvm_xml::edge(node, "attributes")->properties;
    fvm_xml::Properties &cache = fvm_xml::edge(node, AttributeCache)->properties;
    const FVM_Value &prior_key = attribute.properties.find(AttributeKey)->second;
    const fvm_detail::string prior(prior_key.string, fvm_value_string_size(&prior_key));
    fvm_xml::Properties declarations, staged;
    fvm_detail::string key;
    FVM_Result result = xml_stage_attribute_key(*node, name, &prefix, declarations, work, key);
    for (fvm_xml::Properties::const_iterator i = fields.begin(); result == FVM_OK && i != fields.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            break;
        }
        if (i->first == prior)
        {
            staged[key] = i->second;
        }
        else if (!xml_namespace_declaration(i->first.c_str(), i->first.size()))
        {
            bool matches = false;
            result = match_xml_name(*node, i->first.c_str(), i->first.size(), name, work, matches);
            if (result == FVM_OK && !matches && i->first != key)
            {
                staged[i->first] = i->second;
            }
        }
        else
        {
            staged[i->first] = i->second;
        }
    }
    if (result != FVM_OK)
    {
        return result;
    }
    for (fvm_xml::Properties::const_iterator i = declarations.begin(); i != declarations.end(); ++i)
    {
        staged[i->first] = i->second;
    }
    fvm_xml::PropertyFlags flags = fvm_xml::edge(node, "attributes")->attributes;
    if (prefix.type == FVM_VALUE_UNDEFINED)
    {
        for (fvm_xml::Properties::const_iterator i = declarations.begin(); i != declarations.end(); ++i)
        {
            flags[i->first] = FVM_XML_NAME_BINDING;
        }
    }
    if (staged.size() > FVM_XML_MAX_NODES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_xml::Properties wrappers = cache;
    wrappers.erase(prior);
    wrappers[key] = fvm_xml::object(&attribute);
    result = save_name(attribute, name, key);
    if (result == FVM_OK)
    {
        const fvm_xml::Properties::iterator displaced = cache.find(key);
        if (displaced != cache.end() && displaced->second.object != &attribute)
        {
            displaced->second.object->properties.find(AttributeOwner)->second = fvm_xml::object(0);
        }
        fields.swap(staged);
        fvm_xml::edge(node, "attributes")->attributes.swap(flags);
        cache.swap(wrappers);
        xml_sync_attributes(*node);
    }
    return result;
}


/* [GC:] EN/RU: See xml_edit.hpp. / См. xml_edit.hpp. */
FVM_Result xml_append_attribute(fvm_xml::Slots &entries, FVM_Object &node, const XmlName &name,
                                const FVM_Value &text, FVM_ExecutionWorkScope &work)
{
    if (name.uri.type != FVM_VALUE_STRING)
    {
        return FVM_OK;
    }
    FVM_Context *context = node.owner;
    FVM_NativeCallGuard guard(context);
    FVM_Object *parent = 0;
    FVM_Result result = xml_wrap_node(context, &node, parent);
    int already_present = 0;
    if (result == FVM_OK)
    {
        result = xml_has_name(*parent, name, work, already_present);
    }
    if (result != FVM_OK || already_present)
    {
        return result;
    }
    fvm_xml::Properties &fields = fvm_xml::edge(&node, "attributes")->properties;
    fvm_xml::Properties staged = fields;
    fvm_detail::string key;
    result = xml_stage_attribute_key(node, name, 0, staged, work, key);
    if (result != FVM_OK || staged.size() >= FVM_XML_MAX_NODES)
    {
        return result != FVM_OK ? result : FVM_OUT_OF_MEMORY;
    }
    staged[key] = text;
    FVM_Object *attribute = 0;
    result = xml_wrap_attribute(context, text, attribute);
    FVM_ObjectRootScope root(context, attribute);
    if (result == FVM_OK)
    {
        result = save_name(*attribute, name, key);
    }
    FVM_Object *cache = 0;
    if (result == FVM_OK)
    {
        result = attribute_cache(node, cache);
    }
    if (result == FVM_OK)
    {
        result = xml_push_child(entries, fvm_xml::object(attribute));
    }
    if (result == FVM_OK)
    {
        attribute->properties[AttributeOwner] = fvm_xml::object(&node);
        cache->properties[key] = fvm_xml::object(attribute);
        fields.swap(staged);
    }
    return result;
}
}
