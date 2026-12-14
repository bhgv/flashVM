/* Copyright (c) 2026 bhgv
 * [GC:] EN: Change a lexical E4X binding without changing the expanded names of existing nodes.
 * RU: Менять привязку префикса E4X с сохранением полных имён существующих узлов.
 */
#include "xml_namespace_edit.hpp"
#include "core_members.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/value_compare.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstdio>
#include <cstring>

namespace fvm_avm2
{
namespace
{
typedef fvm_detail::string Text;        /* Owned prefix or qualified spelling. */
typedef fvm_xml::Properties Properties; /* Lexical attributes and namespace declarations. */
const char DefaultBinding[] = "xmlns"; /* Lexical key for an unprefixed declaration. */


/* [GC:] EN: Hold a rooted child whose inherited URI needs a local declaration at commit.
 * RU: Удержать ребёнка, которому при публикации нужно объявление унаследованного URI. */
struct ChildBinding
{
    FVM_Object *attributes; /* Borrowed lexical map, rooted by the original tree. */
    Properties staged;      /* Prepared attributes, including the inherited declaration. */
    fvm_xml::PropertyFlags flags; /* Prepared visibility of retained declarations. */
};

typedef fvm_detail::vector<ChildBinding> ChildBindings; /* Child maps to publish together. */


/* EN: Construct one counted lexical key or label with an explicit separator.
 * RU: Построить лексический ключ или имя заданной длины с явным разделителем. */
Text join(const char *prefix, size_t width, char separator, const char *local, size_t size)
{
    fvm_detail::vector<char> bytes(width + 1 + size);
    std::memcpy(bytes.begin(), prefix, width);
    bytes[width] = separator;
    std::memcpy(bytes.begin() + width + 1, local, size);
    return Text(bytes.begin(), bytes.size());
}


/* EN: Return the map key for an ordinary or default namespace declaration.
 * RU: Вернуть ключ объявления обычного префикса или пространства по умолчанию. */
Text binding_key(const Text &prefix)
{
    return prefix.empty() ? Text(DefaultBinding) :
        join(DefaultBinding, sizeof(DefaultBinding) - 1, ':', prefix.c_str(), prefix.size());
}


/* EN: Rename the prefix of a known lexical element or attribute name.
 * RU: Заменить префикс известного лексического имени элемента или атрибута. */
Text rekey(const Text &replacement, const char *name, size_t size, const Text &old)
{
    const size_t start = old.empty() ? 0 : old.size() + 1;
    return join(replacement.c_str(), replacement.size(), ':', name + start, size - start);
}


/* [GC:] EN: Choose an unused serialization prefix at node, excluding the one being rebound.
 * RU: Выбрать свободный префикс записи у node, исключив переназначаемый префикс. */
FVM_Result free_prefix(FVM_Object &node, const Text &excluded, FVM_ExecutionWorkScope &work, Text &out)
{
    Properties bindings;
    FVM_Result result = fvm_xml::namespace_bindings(&node, true, bindings, work);
    for (unsigned int i = 0; result == FVM_OK && i <= FVM_XML_MAX_NODES; ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            break;
        }
        char label[32];
        const int length = std::sprintf(label, "ns%u", i);
        const Text candidate(label, static_cast<size_t>(length));
        if (candidate != excluded && bindings.find(binding_key(candidate)) == bindings.end())
        {
            out = candidate;
            return FVM_OK;
        }
    }
    return result == FVM_OK ? FVM_OUT_OF_MEMORY : result;
}


/* [GC:] EN: Stage a local declaration at each affected child boundary, leaving shadowing intact.
 * RU: Подготовить локальное объявление у каждого затронутого ребёнка, учитывая переобъявления. */
FVM_Result preserve_children(FVM_Object &data, const Text &key, const Text &prefix, const FVM_Value &previous,
                             FVM_ExecutionWorkScope &work, ChildBindings &children)
{
    for (fvm_xml::Slots::const_iterator i = data.indexed.begin(); i != data.indexed.end(); ++i)
    {
        FVM_Object *child = i->second.object;
        bool used = false;
        const FVM_Result result = xml_namespace_used(*child, key, prefix, false, 0, work, used);
        if (result != FVM_OK)
        {
            return result;
        }
        if (used)
        {
            FVM_Object *attributes = fvm_xml::edge(child, "attributes");
            if (attributes->properties.size() >= FVM_XML_MAX_NODES)
            {
                return FVM_OUT_OF_MEMORY;
            }
            ChildBinding edit = {attributes, attributes->properties, attributes->attributes};
            edit.staged[key] = previous;
            edit.flags[key] = FVM_XML_NAME_BINDING;
            children.push_back(edit);
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Stage the element label and attributes using the former binding under a free prefix.
 * RU: Подготовить метку элемента и атрибуты со старым пространством под свободным префиксом. */
FVM_Result preserve_names(FVM_Object &node, const FVM_Value &name, const Text &prefix, const FVM_Value &previous,
                          FVM_ExecutionWorkScope &work, Properties &staged, XmlAttributeKeys &keys,
                          FVM_Value &new_name, FVM_Value &new_prefix, Text &private_key)
{
    const size_t size = fvm_value_string_size(&name);
    const bool rename_node = xml_uses_prefix(name.string, size, prefix, false);
    const Properties &current = fvm_xml::edge(&node, "attributes")->properties;
    bool used = rename_node;
    for (Properties::const_iterator i = current.begin(); i != current.end(); ++i)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (!xml_namespace_declaration(i->first.c_str(), i->first.size()) &&
            xml_uses_prefix(i->first.c_str(), i->first.size(), prefix, true))
        {
            keys[i->first] = Text();
            used = true;
        }
    }
    new_name = name;
    fvm_value_undefined(&new_prefix);
    if (!used)
    {
        staged = current;
        return FVM_OK;
    }
    Text replacement;
    FVM_Result result = free_prefix(node, prefix, work, replacement);
    if (result == FVM_OK)
    {
        result = fvm_value_string_bytes(&new_prefix, replacement.c_str(), replacement.size());
        result = fvm_native_result(node.owner, result, &new_prefix);
    }
    if (result == FVM_OK && rename_node)
    {
        const Text renamed = rekey(replacement, name.string, size, prefix);
        result = fvm_value_string_bytes(&new_name, renamed.c_str(), renamed.size());
        result = fvm_native_result(node.owner, result, &new_name);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    for (Properties::const_iterator i = current.begin(); i != current.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const XmlAttributeKeys::iterator move = keys.find(i->first);
        if (move != keys.end())
        {
            move->second = rekey(replacement, i->first.c_str(), i->first.size(), prefix);
            if (current.find(move->second) != current.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            staged[move->second] = i->second;
        }
        else
        {
            staged[i->first] = i->second;
        }
    }
    private_key = binding_key(replacement);
    staged[private_key] = previous;
    return FVM_OK;
}
}


/* EN: Check whether a lexical name uses prefix. Unprefixed attributes have no default binding.
 * RU: Проверить префикс имени. Атрибуты без префикса обходят пространство по умолчанию. */
bool xml_uses_prefix(const char *text, size_t size, const Text &prefix, bool attribute)
{
    const char *separator = static_cast<const char *>(std::memchr(text, ':', size));
    if (!separator)
    {
        return !attribute && prefix.empty();
    }
    return prefix.size() == static_cast<size_t>(separator - text) &&
        !std::memcmp(text, prefix.c_str(), prefix.size());
}


/* EN: Look for a name using this binding, stopping at its lexical shadow boundaries.
 * RU: Найти имя с данным пространством, не проходя за границы переобъявления префикса. */
FVM_Result xml_namespace_used(FVM_Object &node, const Text &key, const Text &prefix, bool root,
                          unsigned int depth, FVM_ExecutionWorkScope &work, bool &used)
{
    if (depth > FVM_XML_MAX_DEPTH)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Result result = work.step();
    FVM_Object *data = fvm_xml::state(node.owner, &node);
    if (result != FVM_OK || fvm_xml::kind(data) != FVM_XML_ELEMENT)
    {
        return result;
    }
    const Properties &attributes = fvm_xml::edge(&node, "attributes")->properties;
    if (!root && attributes.find(key) != attributes.end())
    {
        return FVM_OK;
    }
    const FVM_Value name = fvm_xml::label(data);
    used = xml_uses_prefix(name.string, fvm_value_string_size(&name), prefix, false);
    for (Properties::const_iterator i = attributes.begin(); !used && i != attributes.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        used = !xml_namespace_declaration(i->first.c_str(), i->first.size()) &&
            xml_uses_prefix(i->first.c_str(), i->first.size(), prefix, true);
    }
    for (fvm_xml::Slots::const_iterator i = data->indexed.begin(); !used && i != data->indexed.end(); ++i)
    {
        result = xml_namespace_used(*i->second.object, key, prefix, false, depth + 1, work, used);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_namespace_edit.hpp. / См. xml_namespace_edit.hpp. */
FVM_Result xml_add_namespace(FVM_Object &node, const FVM_Value &uri, const FVM_Value &argument, FVM_ExecutionWorkScope &work)
{
    const size_t width = fvm_value_string_size(&argument);
    if (argument.type != FVM_VALUE_STRING || (width && !xml_local_name(argument)) ||
        core_name(argument, "xml") || core_name(argument, "xmlns"))
    {
        return FVM_OK;
    }
    const Text prefix(argument.string, width);
    FVM_Value previous;
    bool bound = false;
    FVM_Result result = xml_namespace_uri(node, prefix.c_str(), prefix.size(), false, work, previous, &bound);
    if (result != FVM_OK || fvm_values_strict_equal(previous, uri))
    {
        return result;
    }
    FVM_Object *data = fvm_xml::state(node.owner, &node);
    const FVM_Value name = fvm_xml::label(data);
    if (prefix.empty() && !fvm_value_string_size(&previous) &&
        xml_uses_prefix(name.string, fvm_value_string_size(&name), prefix, false))
    {
        return FVM_OK;
    }
    const Text key = binding_key(prefix);
    FVM_Object *attributes = fvm_xml::edge(&node, "attributes");
    if (!bound && !prefix.empty())
    {
        bool used = false;
        result = xml_namespace_used(node, key, prefix, true, 0, work, used);
        if (result != FVM_OK || used)
        {
            return result;
        }
        if (attributes->properties.size() >= FVM_XML_MAX_NODES)
        {
            return FVM_OUT_OF_MEMORY;
        }
        attributes->properties[key] = uri;
        attributes->attributes.erase(key);
        return FVM_OK;
    }
    FVM_NativeCallGuard guard(node.owner);
    Properties staged;
    ChildBindings children;
    XmlAttributeKeys keys;
    Text private_key;
    FVM_Value new_name, new_prefix;
    result = preserve_children(*data, key, prefix, previous, work, children);
    if (result == FVM_OK)
    {
        result = preserve_names(node, name, prefix, previous, work, staged, keys, new_name, new_prefix, private_key);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    staged.erase(key);
    if (staged.size() >= FVM_XML_MAX_NODES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    staged[key] = uri;
    fvm_xml::PropertyFlags flags = attributes->attributes;
    if (!private_key.empty())
    {
        flags[private_key] = FVM_XML_NAME_BINDING;
    }
    flags.erase(key);
    result = xml_rekey_attribute_cache(node, keys, new_prefix, work);
    if (result == FVM_OK)
    {
        data->properties.find("label")->second = new_name;
        attributes->properties.swap(staged);
        attributes->attributes.swap(flags);
        for (size_t i = 0; i < children.size(); ++i)
        {
            children[i].attributes->properties.swap(children[i].staged);
            children[i].attributes->attributes.swap(children[i].flags);
        }
    }
    return result;
}
}
