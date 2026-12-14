/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain live E4X attribute identities above the shared XML attribute map.
 * RU: Хранить идентичность живых атрибутов E4X над общей картой атрибутов XML.
 */
#include "xml_value.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/xml/xml_internal.hpp"

namespace fvm_avm2
{
namespace
{
const char AttributeCache[] = "avm2Attributes"; /* [GC:] Per-element map from spelling to live wrapper. */
const char AttributeOwner[] = "attributeOwner"; /* [GC:] Attribute's owning element while attached. */
const char AttributeKey[] = "attributeKey"; /* Managed spelling used by indexed edits. */
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_live_attribute(FVM_Object &node, const fvm_detail::string &key, const FVM_Value &text,
                              FVM_ExecutionWorkScope &work, FVM_Object *&out)
{
    FVM_Context *context = node.owner;
    FVM_NativeCallGuard guard(context);
    FVM_Object *cache = fvm_xml::edge(&node, AttributeCache);
    FVM_Result result = FVM_OK;
    if (!cache)
    {
        result = fvm_object_create(context, &cache);
        if (result != FVM_OK)
        {
            return result;
        }
        node.properties[AttributeCache] = fvm_xml::object(cache);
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
}
