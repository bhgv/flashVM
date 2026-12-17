/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rename element, attribute and instruction nodes without moving their identities.
 * RU: Переименовывать элементы, атрибуты и инструкции с сохранением их идентичности.
 */
#include "xml_value.hpp"
#include "xml_notification.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_compare.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstdio>
#include <cstring>

#define FVM_E4X_INVALID_NAME 1117U /* Invalid local XML name. */
#define FVM_E4X_DEFAULT_BINDING "xmlns" /* Lexical default namespace declaration. */
#define FVM_E4X_NAMED_BINDING "xmlns:" /* Prefix of a named namespace declaration. */
#define FVM_E4X_XML_URI "http://www.w3.org/XML/1998/namespace" /* Reserved XML namespace URI. */

namespace fvm_avm2
{
namespace
{
typedef fvm_detail::string Text;        /* Owned lexical prefix. */
typedef fvm_xml::Properties Properties; /* Lexical attributes or namespace declarations. */


/* [GC:] EN: Stage replacement attributes for a rooted node until every string is allocated.
 * RU: Подготовить атрибуты удерживаемого узла до выделения всех строк. */
struct BindingEdit
{
    FVM_Object *attributes; /* Borrowed lexical map owner. */
    Properties values;      /* Prepared attributes, retained by existing nodes and the native call. */
    fvm_xml::PropertyFlags flags; /* Prepared visibility of namespace bindings. */
};

typedef fvm_detail::vector<BindingEdit> Bindings; /* Complete staged namespace changes. */


/* EN: Split a rooted lexical name into its prefix and local part.
 * RU: Разделить удерживаемое имя на префикс и локальную часть. */
void name_parts(const FVM_Value &label, Text &prefix, FVM_Value &local)
{
    size_t size = fvm_value_string_size(&label);
    const char *separator = static_cast<const char *>(std::memchr(label.string, ':', size));
    const size_t width = separator ? static_cast<size_t>(separator - label.string) : 0;
    prefix = Text(label.string, width);
    const size_t start = separator ? width + 1 : 0;
    fvm_value_string_bytes(&local, label.string + start, size - start);
}


/* EN: Build a bounded lexical key or label from three counted segments.
 * RU: Построить лексический ключ или метку из трёх отрезков заданной длины. */
Text join(const char *first, size_t a, const char *second, size_t b, const char *third, size_t c)
{
    fvm_detail::vector<char> bytes(a + b + c);
    char *start = bytes.begin();
    if (a)
    {
        std::memcpy(start, first, a);
    }
    if (b)
    {
        std::memcpy(start + a, second, b);
    }
    if (c)
    {
        std::memcpy(start + a + b, third, c);
    }
    return Text(bytes.empty() ? "" : start, bytes.size());
}


/* EN: Construct a declaration key for an explicit, nonempty prefix.
 * RU: Построить ключ объявления для заданного непустого префикса. */
Text binding_key(const Text &prefix)
{
    return join(FVM_E4X_NAMED_BINDING, sizeof(FVM_E4X_NAMED_BINDING) - 1, prefix.c_str(), prefix.size(), "", 0);
}


/* [GC:] EN: Stage a default or explicit binding on a rooted element.
 * RU: Подготовить объявление префикса или пространства по умолчанию для элемента. */
FVM_Result stage_binding(FVM_Object &node, const Text &key, const FVM_Value &uri, Bindings &edits,
                         bool name_only = false)
{
    FVM_Object *attributes = fvm_xml::edge(&node, "attributes");
    if (attributes->properties.size() >= FVM_XML_MAX_NODES &&
        attributes->properties.find(key) == attributes->properties.end())
    {
        return FVM_OUT_OF_MEMORY;
    }
    BindingEdit entry = {attributes, attributes->properties, attributes->attributes};
    entry.values[key] = uri;
    if (name_only)
    {
        entry.flags[key] = FVM_XML_NAME_BINDING;
    }
    else
    {
        entry.flags.erase(key);
    }
    edits.push_back(entry);
    return FVM_OK;
}


/* [GC:] EN: Keep the old default at each child affected by clearing it on a renamed element.
 * RU: Сохранить прежнее пространство у детей элемента, который переходит в пустое пространство. */
FVM_Result clear_default(FVM_Object &node, const FVM_Value &previous, FVM_ExecutionWorkScope &work, Bindings &edits)
{
    FVM_Result result = stage_binding(node, FVM_E4X_DEFAULT_BINDING, empty_xml_uri(), edits);
    const fvm_xml::Slots &children = fvm_xml::state(node.owner, &node)->indexed;
    for (fvm_xml::Slots::const_iterator i = children.begin(); result == FVM_OK && i != children.end(); ++i)
    {
        result = work.step();
        FVM_Object *child = i->second.object;
        FVM_Object *data = fvm_xml::state(node.owner, child);
        if (result == FVM_OK && fvm_xml::kind(data) == FVM_XML_ELEMENT)
        {
            const Properties &attrs = fvm_xml::edge(child, "attributes")->properties;
            if (attrs.find(FVM_E4X_DEFAULT_BINDING) == attrs.end())
            {
                result = stage_binding(*child, FVM_E4X_DEFAULT_BINDING, previous, edits);
            }
        }
    }
    return result;
}


/* [GC:] EN: Choose an existing or free prefix without changing the meaning of any other name.
 * RU: Выбрать существующий или свободный префикс без изменения смысла других имён. */
FVM_Result select_prefix(FVM_Object &node, const FVM_Value &uri, const FVM_Value &preferred,
                         FVM_ExecutionWorkScope &work, Text &prefix, Bindings &edits)
{
    const size_t uri_size = fvm_value_string_size(&uri);
    FVM_Value current;
    FVM_Result result = xml_namespace_uri(node, "", 0, false, work, current);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!uri_size)
    {
        return fvm_value_string_size(&current) ? clear_default(node, current, work, edits) : FVM_OK;
    }
    if (core_name(uri, FVM_E4X_XML_URI))
    {
        prefix = "xml";
        return FVM_OK;
    }
    Properties bindings;
    result = fvm_xml::namespace_bindings(&node, true, bindings, work);
    if (result != FVM_OK)
    {
        return result;
    }
    if (preferred.type == FVM_VALUE_STRING && xml_local_name(preferred) &&
        !core_name(preferred, "xml") && !core_name(preferred, "xmlns"))
    {
        const Text requested(preferred.string, fvm_value_string_size(&preferred));
        const Text key = binding_key(requested);
        const Properties::const_iterator existing = bindings.find(key);
        if (existing == bindings.end() || fvm_values_strict_equal(existing->second, uri))
        {
            prefix = requested;
            return existing == bindings.end() ? stage_binding(node, key, uri, edits) : FVM_OK;
        }
    }
    if (fvm_values_strict_equal(current, uri))
    {
        return FVM_OK;
    }
    const size_t width = sizeof(FVM_E4X_NAMED_BINDING) - 1;
    for (Properties::const_iterator i = bindings.begin(); i != bindings.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (i->first.size() > width && fvm_values_strict_equal(i->second, uri))
        {
            prefix = Text(i->first.c_str() + width, i->first.size() - width);
            return FVM_OK;
        }
    }
    for (unsigned int i = 0; i <= FVM_XML_MAX_NODES; ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        char label[32];
        const int length = std::sprintf(label, "ns%u", i);
        const Text candidate(label, static_cast<size_t>(length));
        const Text key = binding_key(candidate);
        if (bindings.find(key) == bindings.end())
        {
            prefix = candidate;
            return stage_binding(node, key, uri, edits, true);
        }
    }
    return FVM_OUT_OF_MEMORY;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::rename_call(FVM_Object &value, const FVM_Value &method, size_t count,
                                     const FVM_Value *args, FVM_Value &out)
{
    const bool local_only = core_name(method, "setLocalName");
    const bool rename = core_name(method, "setName");
    const bool namespace_only = core_name(method, "setNamespace");
    if (!local_only && !rename && !namespace_only)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = value.owner;
    if (count != 1)
    {
        return raise_error(context, NativeArgumentError, "XML rename requires one argument",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool list = value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST;
    if (list && value.indexed.size() != 1)
    {
        return raise_error(context, NativeTypeError, "XML rename requires one item", FVM_AVM2_XML_SINGLE_ITEM_ERROR);
    }
    fvm_value_undefined(&out);
    FVM_Object &item = list ? *value.indexed.begin()->second.object : value;
    FVM_Object *node = xml_node(item);
    FVM_Object *data = fvm_xml::state(context, node);
    if (node && (fvm_xml::kind(data) != FVM_XML_ELEMENT && fvm_xml::kind(data) != FVM_XML_INSTRUCTION))
    {
        return FVM_OK;
    }
    FVM_NativeCallGuard guard(context);
    FVM_ObjectRootScope root(context, &item);
    const bool instruction = node && fvm_xml::kind(data) == FVM_XML_INSTRUCTION;
    if (instruction && namespace_only)
    {
        return FVM_OK;
    }
    FVM_Value local, uri, preferred;
    fvm_value_undefined(&preferred);
    uri = frame_.default_xml_uri();
    Text prefix;
    if (namespace_only)
    {
        FVM_Value space = args[0];
        if (library_value_id(context, space) != NativeNamespace)
        {
            const FVM_Result result = LibraryOperation(frame_).construct(NativeNamespace, 1, args, space);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        FVM_ObjectRootScope space_root(context, space.object);
        uri = load_slot(space.object, LibraryFirst);
        preferred = load_slot(space.object, LibrarySecond);
        FVM_Result result = fvm_native_result(context, FVM_OK, &uri);
        if (result == FVM_OK)
        {
            result = fvm_native_result(context, FVM_OK, &preferred);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (node)
        {
            name_parts(fvm_xml::label(data), prefix, local);
        }
        else
        {
            XmlName prior;
            FVM_Value unused;
            xml_read_attribute_name(item, prior, unused);
            local = prior.local;
        }
    }
    else
    {
        XmlName qualified;
        if (xml_qname(context, args[0], qualified))
        {
            local = qualified.local;
            if (qualified.uri.type == FVM_VALUE_STRING)
            {
                uri = qualified.uri;
            }
        }
        else
        {
            local = args[0];
            const FVM_Result result = frame_.coerce_operand(local, StringType, FVM_AVM2_NO_CLASS, true);
            if (result != FVM_OK)
            {
                return result;
            }
            uri = frame_.default_xml_uri();
        }
    }
    if (fvm_value_string_size(&local) > FVM_XML_MAX_BYTES || fvm_value_string_size(&preferred) > FVM_XML_MAX_BYTES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!xml_local_name(local))
    {
        return raise_error(context, NativeTypeError, "Invalid XML local name", FVM_E4X_INVALID_NAME);
    }
    if (!node)
    {
        if (local_only)
        {
            XmlName prior;
            xml_read_attribute_name(item, prior, preferred);
            uri = prior.uri;
        }
        XmlName name = XmlName();
        name.local = local;
        name.uri = uri.type == FVM_VALUE_STRING ? uri : empty_xml_uri();
        name.attribute = true;
        return xml_rename_attribute(item, name, preferred, frame_.script_.work);
    }
    Bindings edits;
    if (!instruction)
    {
        if (local_only)
        {
            FVM_Value ignored;
            name_parts(fvm_xml::label(data), prefix, ignored);
        }
        else
        {
            prefix = Text();
            const FVM_Result result = select_prefix(*node, uri, preferred, frame_.script_.work, prefix, edits);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    const Text name = join(prefix.c_str(), prefix.size(), ":", !prefix.empty(), local.string, fvm_value_string_size(&local));
    const bool observed = xml_notifications_observed(*node);
    FVM_Value old_local;
    if (observed && !namespace_only)
    {
        Text ignored;
        name_parts(fvm_xml::label(data), ignored, old_local);
    }
    FVM_Value managed;
    FVM_Result result = fvm_value_string_bytes(&managed, name.c_str(), name.size());
    result = fvm_native_result(context, result, &managed);
    if (result == FVM_OK)
    {
        for (size_t i = 0; i < edits.size(); ++i)
        {
            BindingEdit &edit = edits[i];
            edit.attributes->properties.swap(edit.values);
            edit.attributes->attributes.swap(edit.flags);
        }
        data->properties.find("label")->second = managed;
        if (observed)
        {
            if (!namespace_only)
            {
                return notify(*node, "nameSet", local, old_local);
            }
            FVM_Value space, empty;
            fvm_value_undefined(&empty);
            result = xml_namespace_value(context, uri, preferred, space);
            return result == FVM_OK ? notify(*node, "namespaceSet", space, empty) : result;
        }
    }
    return result;
}
}
