/* Copyright (c) 2026 bhgv
 * [GC:] EN: Traverse XML children and attributes in managed, ordered AS3 results.
 * RU: Обходить детей и атрибуты XML, возвращая упорядоченные результаты AS3.
 */
#include "xml_value.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cmath>
#include <cstring>

namespace fvm_avm2
{
namespace
{
using fvm_xml::object;

enum ChildFilter
{
    AnyChild,    /* Ordinary wildcard accepts supported child kinds. */
    ElementChild, /* Select elements only. */
    TextChild     /* Select text and CDATA nodes, represented by native text. */
};


/* EN: Match an unqualified counted XML name or the wildcard.
 * RU: Сопоставить XML-имя без пространства либо подстановочный знак. */
bool name_matches(const FVM_Value &key, const char *name, size_t length)
{
    return core_name(key, "*") || (fvm_value_string_size(&key) == length &&
        !std::memcmp(key.string, name, length));
}


/* [GC:] EN: Append attribute leaves, excluding namespace declarations. Values belong to the rooted element.
 * RU: Добавить атрибуты без объявлений пространств. Значения принадлежат удерживаемому элементу. */
FVM_Result attributes(FVM_Object &list, FVM_Object *node, const FVM_Value &key, FVM_ExecutionWorkScope &work)
{
    FVM_Object *attributes = fvm_xml::edge(node, "attributes");
    const fvm_xml::Properties &fields = attributes->properties;
    for (fvm_xml::Properties::const_iterator i = fields.begin(); i != fields.end(); ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const char *name = i->first.c_str();
        const size_t length = i->first.size();
        if (i->first == "xmlns" || (length > 6 && !std::memcmp(name, "xmlns:", 6)) ||
            !name_matches(key, name, length))
        {
            continue;
        }
        FVM_Object *item = 0;
        result = xml_wrap_attribute(list.owner, i->second, item);
        if (result == FVM_OK)
        {
            result = xml_list_add(list, item);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Collect selected children or their descendants in source order. The caller roots list and data.
 * RU: Собрать выбранных детей или потомков в порядке исходника. Вызывающий удерживает list и data. */
FVM_Result children(FVM_Object &list, FVM_Object *data, const FVM_Value &key, bool attribute,
                    bool deep, ChildFilter filter, FVM_ExecutionWorkScope &work)
{
    for (fvm_xml::Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *node = i->second.object;
        FVM_Object *child = fvm_xml::state(list.owner, node);
        const bool element = fvm_xml::kind(child) == FVM_XML_ELEMENT;
        if (attribute && element)
        {
            result = attributes(list, node, key, work);
        }
        else if (!attribute && (filter == TextChild ? fvm_xml::kind(child) == FVM_XML_TEXT :
                               element || (filter == AnyChild && core_name(key, "*"))))
        {
            const FVM_Value name = fvm_xml::label(child);
            if (name_matches(key, name.string, fvm_value_string_size(&name)))
            {
                FVM_Object *item = 0;
                result = xml_wrap_node(list.owner, node, item);
                if (result == FVM_OK)
                {
                    result = xml_list_add(list, item);
                }
            }
        }
        if (result == FVM_OK && deep && element)
        {
            result = children(list, child, key, attribute, true, filter, work);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN: Read a canonical list index. Treat other strings as XML names.
 * RU: Прочитать канонический индекс списка. Остальные строки считать именами XML. */
bool index(const FVM_Value &key, unsigned long &out)
{
    if (key.type == FVM_VALUE_NUMBER)
    {
        out = key.number >= 0 && key.number < FVM_XML_MAX_NODES && std::floor(key.number) == key.number ?
            static_cast<unsigned long>(key.number) : FVM_XML_MAX_NODES;
        return true;
    }
    const size_t length = fvm_value_string_size(&key);
    if (!length || (length > 1 && key.string[0] == '0'))
    {
        return false;
    }
    out = 0;
    for (size_t i = 0; i < length; ++i)
    {
        const char ch = key.string[i];
        if (ch < '0' || ch > '9')
        {
            return false;
        }
        if (out < FVM_XML_MAX_NODES)
        {
            out = out * 10 + static_cast<unsigned long>(ch - '0');
        }
    }
    return true;
}


/* [GC:] EN: Produce one list from a rooted XML or XMLList. With ordinal set,
 * select that immediate child of each item instead of applying the name query.
 * RU: Собрать список из удерживаемого XML или XMLList. Если задан ordinal,
 * выбрать дочерний узел с этим номером у каждого элемента вместо поиска по имени. */
FVM_Result query(FVM_Object &value, const FVM_Value &key, bool attribute, bool deep, ChildFilter filter,
                 FVM_ExecutionWorkScope &work, FVM_Value &out, const unsigned long *ordinal = 0)
{
    FVM_Object *list = 0;
    FVM_Result result = xml_make_list(value.owner, list);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(value.owner, list);
    const bool multiple = value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST;
    const size_t count = multiple ? value.indexed.size() : 1;
    for (size_t i = 0; i < count; ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *item = multiple ? value.indexed.find(i)->second.object : &value;
        FVM_Object *node = xml_node(*item);
        if (node)
        {
            FVM_Object *data = fvm_xml::state(value.owner, node);
            if (ordinal)
            {
                const fvm_xml::Slots::const_iterator entry = data->indexed.find(*ordinal);
                if (entry != data->indexed.end())
                {
                    FVM_Object *child = 0;
                    result = xml_wrap_node(value.owner, entry->second.object, child);
                    if (result == FVM_OK)
                    {
                        result = xml_list_add(*list, child);
                    }
                }
            }
            else
            {
                result = attribute && !deep ? attributes(*list, node, key, work) :
                    children(*list, data, key, attribute, deep, filter, work);
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    out = object(list);
    return FVM_OK;
}
}


/* EN: Match one XML element's immediate children or attributes.
 * RU: Проверить непосредственных детей или атрибуты одного элемента. */
static FVM_Result has_node_name(FVM_Object &item, const FVM_Value &key, bool attribute,
                                FVM_ExecutionWorkScope &work, int &present)
{
    FVM_Object *node = xml_node(item);
    FVM_Object *data = fvm_xml::state(item.owner, node);
    if (!data || fvm_xml::kind(data) != FVM_XML_ELEMENT)
    {
        return FVM_OK;
    }
    if (attribute)
    {
        const fvm_xml::Properties &fields = fvm_xml::edge(node, "attributes")->properties;
        for (fvm_xml::Properties::const_iterator i = fields.begin(); i != fields.end(); ++i)
        {
            const FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (i->first == "xmlns" || (i->first.size() > 6 && !std::memcmp(i->first.c_str(), "xmlns:", 6)))
            {
                continue;
            }
            if (name_matches(key, i->first.c_str(), i->first.size()))
            {
                present = 1;
                return FVM_OK;
            }
        }
        return FVM_OK;
    }
    for (fvm_xml::Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *child = fvm_xml::state(item.owner, i->second.object);
        const FVM_Value name = fvm_xml::label(child);
        if (core_name(key, "*") || (fvm_xml::kind(child) == FVM_XML_ELEMENT &&
            name_matches(key, name.string, fvm_value_string_size(&name))))
        {
            present = 1;
            return FVM_OK;
        }
    }
    return FVM_OK;
}


/* EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_has_name(FVM_Object &value, const FVM_Value &name, bool attribute,
                        FVM_ExecutionWorkScope &work, int &present)
{
    present = 0;
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        return has_node_name(value, name, attribute, work, present);
    }
    for (fvm_xml::Slots::const_iterator i = value.indexed.begin(); i != value.indexed.end(); ++i)
    {
        FVM_Result result = work.step();
        if (result == FVM_OK)
        {
            result = has_node_name(*i->second.object, name, attribute, work, present);
        }
        if (result != FVM_OK || present)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result append_xml_selection(FVM_Object &list, const FVM_Value &key, const FVM_Value &value,
                                FVM_ExecutionWorkScope &work)
{
    unsigned long position;
    if (list.resource_kind != FVM_RESOURCE_AVM2_XML_LIST || !list.resource_result_valid ||
        !index(key, position) || position < list.indexed.size() || position >= FVM_XML_MAX_NODES ||
        !xml_value(list.owner, value) || value.object->resource_kind != FVM_RESOURCE_AVM2_XML)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Result result = work.step();
    return result == FVM_OK ? xml_list_add(list, value.object) : result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_select(FVM_Object &value, const FVM_Value &key, bool attribute, bool deep,
                      FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    unsigned long position;
    if (!attribute && !deep && index(key, position))
    {
        fvm_value_undefined(&out);
        if (value.resource_kind == FVM_RESOURCE_AVM2_XML)
        {
            if (!position)
            {
                out = object(&value);
            }
        }
        else
        {
            const fvm_xml::Slots::const_iterator entry = value.indexed.find(position);
            if (entry != value.indexed.end())
            {
                out = entry->second;
            }
        }
        return FVM_OK;
    }
    return query(value, key, attribute, deep, AnyChild, work, out);
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::call(FVM_Object &value, const FVM_Value &name, size_t count,
                              const FVM_Value *args, FVM_Value &out)
{
    if (core_name(name, "contains"))
    {
        return contains(value, count, args, out);
    }
    const FVM_Result tree = xml_tree_call(value, name, count, frame_.script_.work, out);
    if (tree != FVM_NOT_FOUND)
    {
        return tree;
    }
    const bool length = core_name(name, "length");
    const bool markup = core_name(name, "toXMLString");
    const bool plain = core_name(name, "toString");
    const bool descendants = core_name(name, "descendants");
    const bool attribute = core_name(name, "attribute");
    const bool all_attributes = core_name(name, "attributes");
    const bool child = core_name(name, "child");
    const bool children = core_name(name, "children");
    const bool elements = core_name(name, "elements");
    const bool text = core_name(name, "text");
    const bool key_arg = child || attribute || descendants || elements;
    if (!length && !markup && !plain && !key_arg && !children && !all_attributes && !text)
    {
        return FVM_UNSUPPORTED;
    }
    if (count > static_cast<size_t>(key_arg) || (!count && (child || attribute)))
    {
        return raise_error(value.owner, NativeArgumentError, "Wrong number of XML method arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (length)
    {
        fvm_value_number(&out, value.resource_kind == FVM_RESOURCE_AVM2_XML ? 1 :
                         static_cast<double>(value.indexed.size()));
        return FVM_OK;
    }
    if (markup || plain)
    {
        return xml_format(value, markup, frame_.script_.work, out);
    }
    FVM_Value key;
    fvm_value_string(&key, "*");
    if (count)
    {
        key = args[0];
        const FVM_Result result = frame_.coerce_operand(key, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const ChildFilter filter = text ? TextChild : elements ? ElementChild : AnyChild;
    const bool attribute_name = child && fvm_value_string_size(&key) && key.string[0] == '@';
    if (attribute_name)
    {
        const FVM_Result result = fvm_value_string_bytes(&key, key.string + 1, fvm_value_string_size(&key) - 1);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    unsigned long ordinal;
    return query(value, key, attribute || all_attributes || attribute_name, descendants,
                 filter, frame_.script_.work, out, child && !attribute_name && index(key, ordinal) ? &ordinal : 0);
}
}
