/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose names and namespace declarations from rooted XML nodes and attributes.
 * RU: Возвращать имена и пространства удерживаемых узлов XML и атрибутов.
 */
#include "xml_value.hpp"
#include "xml_namespace_edit.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/value_compare.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstdio>

namespace fvm_avm2
{
namespace
{
enum AttributeSlot
{
    AttributeLocal, /* Counted local name copied from the owning element. */
    AttributeUri,   /* Resolved URI from the owning element. */
    AttributePrefix /* Prefix spelling of the current name. */
};


/* [GC:] EN: Borrow the expanded name of a rooted label for the duration of one operation.
 * RU: Заимствовать полное имя удерживаемой метки на время одной операции. */
FVM_Result split(FVM_Object &node, const char *text, size_t size, bool attribute,
                 FVM_ExecutionWorkScope &work, XmlName &name, FVM_Value &prefix)
{
    const char *sep = static_cast<const char *>(std::memchr(text, ':', size));
    const size_t width = sep ? static_cast<size_t>(sep - text) : 0;
    const size_t start = sep ? width + 1 : 0;
    FVM_Result result = fvm_value_string_bytes(&name.local, text + start, size - start);
    if (result == FVM_OK)
    {
        result = fvm_value_string_bytes(&prefix, text, width);
    }
    if (result == FVM_OK)
    {
        name.attribute = attribute;
        result = xml_namespace_uri(node, text, width, attribute, work, name.uri);
    }
    return result;
}


/* [GC:] EN: Construct a QName or Namespace from counted, owner-local URI and name values.
 * RU: Создать QName или Namespace из локальных URI и имени заданной длины. */
FVM_Result name_value(FVM_Context *context, GlobalNative id, FVM_Value uri, FVM_Value text, FVM_Value &out,
                      bool attribute = false)
{
    FVM_NativeCallGuard guard(context);
    FVM_Result result = fvm_native_result(context, FVM_OK, &uri);
    if (result == FVM_OK)
    {
        result = fvm_native_result(context, FVM_OK, &text);
    }
    if (result == FVM_OK)
    {
        result = new_library_value(context, id, out);
    }
    if (result == FVM_OK)
    {
        out.object->indexed[LibraryFirst] = uri;
        out.object->indexed[LibrarySecond] = text;
        if (attribute)
        {
            fvm_value_boolean(&out.object->indexed[LibraryThird], 1);
        }
    }
    return result;
}


/* EN: Report the name's current visible prefix, or undefined for a retained URI.
 * RU: Вернуть видимый префикс имени или undefined для сохранённого URI. */
FVM_Result visible_prefix(FVM_Object &node, const FVM_Value &uri, FVM_Value &prefix, FVM_ExecutionWorkScope &work)
{
    FVM_NativeCallGuard guard(node.owner);
    if (!fvm_value_string_size(&uri))
    {
        return fvm_value_string(&prefix, "");
    }
    FVM_Value visible;
    const FVM_Result result = xml_namespace_uri(node, prefix.string, fvm_value_string_size(&prefix), false,
                                               work, visible, 0, true);
    if (result != FVM_OK || fvm_values_strict_equal(uri, visible))
    {
        return result;
    }
    fvm_value_undefined(&prefix);
    fvm_xml::Properties bindings;
    const FVM_Result declared = fvm_xml::namespace_bindings(&node, true, bindings, work, true);
    if (declared != FVM_OK)
    {
        return declared;
    }
    for (fvm_xml::Properties::const_iterator i = bindings.begin(); i != bindings.end(); ++i)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        if (fvm_values_strict_equal(i->second, uri))
        {
            const size_t width = i->first == "xmlns" ? i->first.size() : sizeof("xmlns:") - 1;
            const FVM_Result read = fvm_value_string_bytes(&prefix, i->first.c_str() + width, i->first.size() - width);
            return fvm_native_result(node.owner, read, &prefix);
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_namespace_value(FVM_Context *context, FVM_Value uri, FVM_Value prefix, FVM_Value &out)
{
    return name_value(context, NativeNamespace, uri, prefix, out);
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_attribute_label(FVM_Object &attribute, FVM_Object &owner, const char *text, size_t size,
                               FVM_ExecutionWorkScope &work)
{
    XmlName name;
    FVM_Value prefix;
    FVM_NativeCallGuard guard(owner.owner);
    const FVM_Result result = split(owner, text, size, true, work, name, prefix);
    return result == FVM_OK ? xml_store_attribute_name(attribute, name, prefix) : result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
void xml_read_attribute_name(const FVM_Object &attribute, XmlName &name, FVM_Value &prefix)
{
    name = XmlName();
    name.attribute = true;
    name.local = load_slot(&attribute, AttributeLocal);
    name.uri = load_slot(&attribute, AttributeUri);
    prefix = load_slot(&attribute, AttributePrefix);
}


/* [GC:] EN/RU: See xml_namespace_edit.hpp. / См. xml_namespace_edit.hpp. */
void xml_publish_attribute_prefix(FVM_Object &attribute, const FVM_Value &prefix)
{
    attribute.indexed.find(AttributePrefix)->second = prefix;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_store_attribute_name(FVM_Object &attribute, XmlName name, FVM_Value prefix)
{
    FVM_Context *context = attribute.owner;
    FVM_NativeCallGuard guard(context);
    FVM_Result result = fvm_native_result(context, FVM_OK, &name.local);
    result = fvm_native_result(context, result, &name.uri);
    result = fvm_native_result(context, result, &prefix);
    if (result == FVM_OK)
    {
        attribute.indexed[AttributeLocal] = name.local;
        attribute.indexed[AttributeUri] = name.uri;
        attribute.indexed[AttributePrefix] = prefix;
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_inspect_name(FVM_Object &value, const FVM_Value &method, size_t count, const FVM_Value *args,
                            FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const bool space = core_name(method, "namespace");
    const bool qualified = core_name(method, "name");
    if (!space && !qualified && !core_name(method, "localName"))
    {
        return FVM_NOT_FOUND;
    }
    if (count > static_cast<size_t>(space))
    {
        return raise_error(value.owner, NativeArgumentError, "Invalid XML name method arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST && value.indexed.size() != 1)
    {
        const char *member = space ? "namespace" : qualified ? "name" : "localName";
        char message[112];
        std::snprintf(message, sizeof(message), "Error #1086: The %s method only works on lists containing one item.", member);
        return raise_error(value.owner, NativeTypeError, message, FVM_AVM2_XML_SINGLE_ITEM_ERROR);
    }
    FVM_Object &item = value.resource_kind == FVM_RESOURCE_AVM2_XML ? value : *value.indexed.begin()->second.object;
    FVM_Object *node = xml_node(item);
    FVM_Object *data = fvm_xml::state(value.owner, node);
    XmlName name;
    FVM_Value prefix;
    if (count)
    {
        FVM_Value requested = args[0];
        FVM_Result result = coerce(value.owner, requested, StringType, true);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_undefined(&out);
        bool declared = false;
        if (node)
        {
            result = xml_namespace_uri(*node, requested.string, fvm_value_string_size(&requested), false,
                                       work, name.uri, &declared, true);
        }
        return result == FVM_OK && declared ? name_value(value.owner, NativeNamespace, name.uri, requested, out) : result;
    }
    if (data && fvm_xml::kind(data) == FVM_XML_ELEMENT)
    {
        const FVM_Value label = fvm_xml::label(data);
        const FVM_Result result = split(*node, label.string, fvm_value_string_size(&label), false, work, name, prefix);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else if (data && fvm_xml::kind(data) == FVM_XML_INSTRUCTION && !space)
    {
        name.local = fvm_xml::label(data);
        fvm_value_string(&name.uri, "");
    }
    else if (!data)
    {
        xml_read_attribute_name(item, name, prefix);
    }
    else
    {
        fvm_value_undefined(&name.local);
    }
    if (name.local.type != FVM_VALUE_STRING)
    {
        out = fvm_xml::object(0);
        return FVM_OK;
    }
    if (space || qualified)
    {
        FVM_Object *owner = node ? node : xml_attribute_owner(item);
        if (space && owner)
        {
            const FVM_Result result = visible_prefix(*owner, name.uri, prefix, work);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return name_value(value.owner, space ? NativeNamespace : NativeQName, name.uri,
                          space ? prefix : name.local, out, qualified && name.attribute);
    }
    out = name.local;
    return fvm_native_result(value.owner, FVM_OK, &out);
}
}
