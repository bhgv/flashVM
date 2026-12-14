/* Copyright (c) 2026 bhgv
 * [GC:] EN: Compare E4X nodes, lists and simple content within the frame budget.
 * RU: Сравнивать узлы E4X, списки и простое содержимое в пределах бюджета кадра.
 */
#include "xml_value.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "../core/value_compare.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* EN: Match an owned XMLList. Its native slots are ordered XML values.
 * RU: Распознать XMLList своего контекста с упорядоченными значениями XML. */
FVM_Object *list_value(FVM_Context *context, const FVM_Value &value)
{
    return xml_value(context, value) && value.object->resource_kind == FVM_RESOURCE_AVM2_XML_LIST ? value.object : 0;
}


/* [GC:] EN: Build a key from the local name and in-scope namespace URI. A
 * default declaration applies to elements. Unqualified attributes use no URI.
 * RU: Составить ключ из локального имени и URI текущей области. Объявление
 * по умолчанию относится к элементам, у простых атрибутов URI пустой. */
FVM_Result qualified_key(FVM_Object &node, const FVM_Value &name, bool attribute, fvm_detail::string &key)
{
    const size_t size = fvm_value_string_size(&name);
    const char *colon = static_cast<const char *>(std::memchr(name.string, ':', size));
    const size_t prefix_size = colon ? static_cast<size_t>(colon - name.string) : 0;
    FVM_Value uri;
    fvm_value_string(&uri, "");
    if (prefix_size || !attribute)
    {
        FVM_Value prefix;
        FVM_Result result = fvm_value_string_bytes(&prefix, name.string, prefix_size);
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_xml::namespace_value(node.owner, &node, prefix, false, &uri);
        if (result != FVM_OK)
        {
            return result;
        }
        if (uri.type == FVM_VALUE_NULL)
        {
            if (prefix_size == 3 && !std::memcmp(name.string, "xml", 3))
            {
                fvm_value_string(&uri, "http://www.w3.org/XML/1998/namespace");
            }
            else if (colon)
            {
                /* The shared parser retains undeclared prefixes as text. */
                fvm_detail::string unresolved(name.string, size);
                key.swap(unresolved);
                return FVM_OK;
            }
            else
            {
                fvm_value_string(&uri, "");
            }
        }
    }
    const size_t name_offset = colon ? prefix_size + 1 : 0;
    const size_t uri_size = fvm_value_string_size(&uri);
    const size_t local_size = size - name_offset;
    fvm_detail::vector<char> bytes(uri_size + 1 + local_size);
    std::memcpy(bytes.begin(), uri.string, uri_size);
    bytes[uri_size] = '\0';
    std::memcpy(bytes.begin() + uri_size + 1, name.string + name_offset, local_size);
    fvm_detail::string expanded(bytes.begin(), bytes.size());
    key.swap(expanded);
    return FVM_OK;
}


/* [GC:] EN: Index the rooted element's attributes by expanded name. Declarations
 * supply the namespace scope and do not enter the attribute comparison.
 * RU: Индексировать атрибуты удерживаемого элемента по полным именам.
 * Объявления пространств определяют область имён и не входят в сравнение. */
FVM_Result attribute_keys(FVM_Object &node, FVM_ExecutionWorkScope &work, fvm_xml::Properties &out)
{
    FVM_Object *store = fvm_xml::edge(&node, "attributes");
    if (!store)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_xml::Properties &properties = store->properties;
    for (fvm_xml::Properties::const_iterator i = properties.begin(); i != properties.end(); ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const char *text = i->first.c_str();
        const size_t size = i->first.size();
        if (i->first == "xmlns" || (size > 6 && !std::memcmp(text, "xmlns:", 6)))
        {
            continue;
        }
        FVM_Value name;
        result = fvm_value_string_bytes(&name, text, size);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_detail::string key;
        result = qualified_key(node, name, true, key);
        if (result != FVM_OK)
        {
            return result;
        }
        out[key] = i->second;
    }
    return FVM_OK;
}


/* [GC:] EN: Compare the two rooted nodes' names, values, attributes and
 * descendants. Only the bounded native tree is traversed, without script calls.
 * RU: Сравнить имена, значения, атрибуты и потомков удерживаемых узлов.
 * Обход ограничен нативным деревом и обходится без вызовов скрипта. */
FVM_Result equal_tree(FVM_Object &left, FVM_Object &right, FVM_ExecutionWorkScope &work, unsigned int depth, bool &matches)
{
    matches = false;
    if (depth >= FVM_XML_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = work.step();
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *a = fvm_xml::state(left.owner, &left);
    FVM_Object *b = fvm_xml::state(right.owner, &right);
    if (!a || !b)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int kind = fvm_xml::kind(a);
    if (kind != fvm_xml::kind(b) || a->indexed.size() != b->indexed.size())
    {
        return FVM_OK;
    }
    if (kind == FVM_XML_ELEMENT)
    {
        fvm_detail::string first, second;
        result = qualified_key(left, fvm_xml::label(a), false, first);
        if (result == FVM_OK)
        {
            result = qualified_key(right, fvm_xml::label(b), false, second);
        }
        if (result != FVM_OK || first != second)
        {
            return result;
        }
        fvm_xml::Properties a_keys, b_keys;
        result = attribute_keys(left, work, a_keys);
        if (result == FVM_OK)
        {
            result = attribute_keys(right, work, b_keys);
        }
        if (result != FVM_OK || a_keys.size() != b_keys.size())
        {
            return result;
        }
        for (fvm_xml::Properties::const_iterator i = a_keys.begin(); i != a_keys.end(); ++i)
        {
            const fvm_xml::Properties::const_iterator j = b_keys.find(i->first);
            if (j == b_keys.end() || !fvm_values_strict_equal(i->second, j->second))
            {
                return FVM_OK;
            }
        }
    }
    else if (!fvm_values_strict_equal(fvm_xml::label(a), fvm_xml::label(b)))
    {
        return FVM_OK;
    }
    if (kind == FVM_XML_INSTRUCTION &&
        !fvm_values_strict_equal(a->properties.find(FVM_XML_INSTRUCTION_DATA)->second,
                                 b->properties.find(FVM_XML_INSTRUCTION_DATA)->second))
    {
        return FVM_OK;
    }
    for (fvm_xml::Slots::const_iterator i = a->indexed.begin(); i != a->indexed.end(); ++i)
    {
        const fvm_xml::Slots::const_iterator j = b->indexed.find(i->first);
        if (j == b->indexed.end())
        {
            return FVM_OK;
        }
        bool child_matches = false;
        result = equal_tree(*i->second.object, *j->second.object, work, depth + 1, child_matches);
        if (result != FVM_OK || !child_matches)
        {
            return result;
        }
    }
    matches = true;
    return FVM_OK;
}


/* EN: Check whether an XML wrapper carries text or an attribute snapshot.
 * RU: Проверить, хранит ли обёртка XML текст или снимок атрибута. */
bool text_like(FVM_Object &value)
{
    FVM_Object *node = xml_node(value);
    return !node || fvm_xml::kind(fvm_xml::state(value.owner, node)) == FVM_XML_TEXT;
}


/* [GC:] EN: Compare two individual XML wrappers structurally.
 * RU: Сравнить структуру двух одиночных обёрток XML. */
FVM_Result equal_node(FVM_Object &left, FVM_Object &right, FVM_ExecutionWorkScope &work, bool &matches)
{
    FVM_Object *a = xml_node(left);
    FVM_Object *b = xml_node(right);
    if (a && b && a != b)
    {
        return equal_tree(*a, *b, work, 0, matches);
    }
    matches = a == b && (a || fvm_values_strict_equal(left.resource_result, right.resource_result));
    return FVM_OK;
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::equal(const FVM_Value &left, const FVM_Value &right, bool &matches)
{
    FVM_Context *context = frame_.script_.context;
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    FVM_Object *a = list_value(context, left);
    FVM_Object *b = list_value(context, right);
    matches = false;
    const FVM_Result charged = work.step();
    if (charged != FVM_OK)
    {
        return charged;
    }
    if (a && b)
    {
        if (a->indexed.size() != b->indexed.size())
        {
            return FVM_OK;
        }
        for (fvm_xml::Slots::const_iterator i = a->indexed.begin(); i != a->indexed.end(); ++i)
        {
            const fvm_xml::Slots::const_iterator j = b->indexed.find(i->first);
            if (j == b->indexed.end())
            {
                matches = false;
                return FVM_OK;
            }
            const FVM_Result result = equal(i->second, j->second, matches);
            if (result != FVM_OK || !matches)
            {
                return result;
            }
        }
        matches = true;
        return FVM_OK;
    }
    if (a || b)
    {
        FVM_Object &list = a ? *a : *b;
        const FVM_Value &other = a ? right : left;
        if (list.indexed.size() == 1)
        {
            return equal(list.indexed.begin()->second, other, matches);
        }
        matches = list.indexed.empty() && other.type == FVM_VALUE_UNDEFINED;
        return FVM_OK;
    }
    const bool left_xml = xml_value(context, left);
    const bool right_xml = xml_value(context, right);
    FVM_Object &node = *(left_xml ? left.object : right.object);
    const FVM_Value &other = left_xml ? right : left;
    FVM_Object *simple = &node;
    if (left_xml && right_xml)
    {
        const bool text = text_like(node);
        const bool other_text = text_like(*other.object);
        if (!text && !other_text)
        {
            return equal_node(node, *other.object, work, matches);
        }
        if (text)
        {
            simple = other_text ? 0 : other.object;
        }
    }
    if (simple)
    {
        bool complex = false;
        const FVM_Result result = xml_complex_content(*simple, work, complex);
        if (result != FVM_OK || complex)
        {
            return result;
        }
    }
    fvm_detail::vector<FVM_Value> texts(2);
    FVM_ValueVectorRootScope roots(context, texts);
    FVM_Result result = xml_format(node, false, work, texts[0]);
    if (result == FVM_OK)
    {
        texts[1] = other;
        result = frame_.coerce_operand(texts[1], StringType, FVM_AVM2_NO_CLASS, true);
    }
    if (result == FVM_OK)
    {
        matches = fvm_values_strict_equal(texts[0], texts[1]);
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::contains(FVM_Object &value, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = value.owner;
    if (count != 1)
    {
        return raise_error(context, NativeArgumentError, "XML.contains expects one argument", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    bool matches = false;
    FVM_Result result = FVM_OK;
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST)
    {
        for (fvm_xml::Slots::const_iterator i = value.indexed.begin(); result == FVM_OK && !matches &&
            i != value.indexed.end(); ++i)
        {
            result = equal(i->second, args[0], matches);
        }
    }
    else if (xml_value(context, args[0]) && args[0].object->resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        result = equal_node(value, *args[0].object, frame_.script_.work, matches);
    }
    if (result == FVM_OK)
    {
        fvm_value_boolean(&out, matches);
    }
    return result;
}
}
