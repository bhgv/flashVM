/* Copyright (c) 2026 bhgv
 * [GC:] EN: Traverse XML children and attributes in managed, ordered AS3 results.
 * RU: Обходить детей и атрибуты XML, возвращая упорядоченные результаты AS3.
 */
#include "xml_value.hpp"
#include "xml_notification.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_compare.hpp"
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
    TextChild,    /* Select text and CDATA nodes, represented by native text. */
    CommentChild, /* Select comments. */
    InstructionChild /* Select processing instructions by their target. */
};


/* [GC:] EN: Append attribute leaves, excluding namespace declarations. Values belong to the rooted element.
 * RU: Добавить атрибуты без объявлений пространств. Значения принадлежат удерживаемому элементу. */
FVM_Result attributes(FVM_Object &list, FVM_Object *node, const XmlName &key, FVM_ExecutionWorkScope &work)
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
        if (xml_namespace_declaration(name, length))
        {
            continue;
        }
        bool matches;
        result = match_xml_name(*node, name, length, key, work, matches);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!matches)
        {
            continue;
        }
        FVM_Object *item = 0;
        result = xml_live_attribute(*node, i->first, i->second, work, item);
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


/* EN: Classify a child before matching its expanded name or instruction target.
 * RU: Сверить вид узла перед проверкой полного имени или цели инструкции. */
bool child_kind(unsigned int type, ChildFilter filter, const XmlName &key)
{
    switch (filter)
    {
    case TextChild: return type == FVM_XML_TEXT;
    case CommentChild: return type == FVM_XML_COMMENT;
    case InstructionChild: return type == FVM_XML_INSTRUCTION;
    case ElementChild: return type == FVM_XML_ELEMENT;
    default: return type == FVM_XML_ELEMENT || (core_name(key.local, "*") && key.uri.type == FVM_VALUE_NULL);
    }
}


/* [GC:] EN: Collect selected children or their descendants in source order. The caller roots list and data.
 * RU: Собрать выбранных детей или потомков в порядке исходника. Вызывающий удерживает list и data. */
FVM_Result children(FVM_Object &list, FVM_Object *data, const XmlName &key, bool deep, ChildFilter filter, FVM_ExecutionWorkScope &work)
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
        const unsigned int type = fvm_xml::kind(child);
        const bool element = type == FVM_XML_ELEMENT;
        if (key.attribute && element)
        {
            result = attributes(list, node, key, work);
        }
        else if (!key.attribute && child_kind(type, filter, key))
        {
            const FVM_Value name = fvm_xml::label(child);
            bool matches = !element;
            if (element)
            {
                result = match_xml_name(*node, name.string, fvm_value_string_size(&name), key, work, matches);
            }
            if (filter == InstructionChild)
            {
                matches = core_name(key.local, "*") || fvm_values_strict_equal(name, key.local);
            }
            if (result == FVM_OK && matches)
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
            result = children(list, child, key, true, filter, work);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


} // namespace


/* EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
bool xml_index(const FVM_Value &key, unsigned long &out)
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


namespace
{


/* [GC:] EN: Produce one list from a rooted XML or XMLList. With ordinal set,
 * select that immediate child of each item instead of applying the name query.
 * RU: Собрать список из удерживаемого XML или XMLList. Если задан ordinal,
 * выбрать дочерний узел с этим номером у каждого элемента вместо поиска по имени. */
FVM_Result query(FVM_Object &value, const XmlName &key, bool deep, ChildFilter filter,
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
                result = key.attribute && !deep ? attributes(*list, node, key, work) :
                    children(*list, data, key, deep, filter, work);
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
static FVM_Result has_node_name(FVM_Object &item, const XmlName &key, FVM_ExecutionWorkScope &work, int &present)
{
    FVM_Object *node = xml_node(item);
    FVM_Object *data = fvm_xml::state(item.owner, node);
    if (!data || fvm_xml::kind(data) != FVM_XML_ELEMENT)
    {
        return FVM_OK;
    }
    if (key.attribute)
    {
        const fvm_xml::Properties &fields = fvm_xml::edge(node, "attributes")->properties;
        for (fvm_xml::Properties::const_iterator i = fields.begin(); i != fields.end(); ++i)
        {
            const FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (!xml_namespace_declaration(i->first.c_str(), i->first.size()))
            {
                bool matched;
                const FVM_Result found = match_xml_name(*node, i->first.c_str(), i->first.size(), key, work, matched);
                if (found != FVM_OK || matched)
                {
                    present = found == FVM_OK && matched;
                    return found;
                }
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
        FVM_Object *child_node = i->second.object;
        FVM_Object *child = fvm_xml::state(item.owner, child_node);
        if (fvm_xml::kind(child) == FVM_XML_ELEMENT)
        {
            const FVM_Value local = fvm_xml::label(child);
            bool matched;
            const FVM_Result found = match_xml_name(*child_node, local.string, fvm_value_string_size(&local), key, work, matched);
            if (found != FVM_OK || matched)
            {
                present = found == FVM_OK && matched;
                return found;
            }
        }
        else if (core_name(key.local, "*") && key.uri.type == FVM_VALUE_NULL)
        {
            present = 1;
            return FVM_OK;
        }
    }
    return FVM_OK;
}


/* EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_has_name(FVM_Object &value, const XmlName &name, FVM_ExecutionWorkScope &work, int &present)
{
    present = 0;
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        return has_node_name(value, name, work, present);
    }
    for (fvm_xml::Slots::const_iterator i = value.indexed.begin(); i != value.indexed.end(); ++i)
    {
        FVM_Result result = work.step();
        if (result == FVM_OK)
        {
            result = has_node_name(*i->second.object, name, work, present);
        }
        if (result != FVM_OK || present)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_select(FVM_Object &value, const XmlName &key, bool deep,
                      FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    unsigned long position;
    if (key.indexed && !key.attribute && !deep && xml_index(key.local, position))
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
    const FVM_Result result = query(value, key, deep, AnyChild, work, out);
    return result == FVM_OK && !deep && (xml_local_name(key.local) || (!key.attribute && core_name(key.local, "*"))) ?
        xml_set_list_origin(*out.object, value, key) : result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::call(FVM_Object &value, const FVM_Value &name, size_t count,
                              const FVM_Value *args, FVM_Value &out)
{
    if (xml_notification_method(name))
    {
        return notification_call(value, name, count, args, out);
    }
    if (core_name(name, "contains"))
    {
        return contains(value, count, args, out);
    }
    const FVM_Result namespaces = namespace_call(value, name, count, args, out);
    if (namespaces != FVM_NOT_FOUND)
    {
        return namespaces;
    }
    const FVM_Result property = property_call(value, name, count, args, out);
    if (property != FVM_NOT_FOUND)
    {
        return property;
    }
    const FVM_Result edited = child_call(value, name, count, args, out);
    if (edited != FVM_NOT_FOUND)
    {
        return edited;
    }
    const FVM_Result renamed = rename_call(value, name, count, args, out);
    if (renamed != FVM_NOT_FOUND)
    {
        return renamed;
    }
    const FVM_Result named = xml_inspect_name(value, name, count, args, frame_.script_.work, out);
    if (named != FVM_NOT_FOUND)
    {
        return named;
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
    const bool comments = core_name(name, "comments");
    const bool instructions = core_name(name, "processingInstructions");
    const bool key_arg = child || attribute || descendants || elements || instructions;
    if (!length && !markup && !plain && !key_arg && !children && !all_attributes && !text && !comments)
    {
        return call_simple_string(value, name, count, args, out);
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
    XmlName selector;
    const FVM_Result selected = selection_name(count ? args[0] : key, attribute || all_attributes, selector, child);
    if (selected != FVM_OK)
    {
        return selected;
    }
    const ChildFilter filter = text ? TextChild : elements ? ElementChild :
        comments ? CommentChild : instructions ? InstructionChild : AnyChild;
    unsigned long ordinal;
    const bool direct_index = child && selector.indexed && !selector.attribute && xml_index(selector.local, ordinal);
    const FVM_Result result = query(value, selector, descendants, filter, frame_.script_.work, out, direct_index ? &ordinal : 0);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool element_origin = elements && !selector.attribute && !out.object->indexed.empty();
    const bool named_origin = (attribute || child || element_origin ||
        (elements && value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST)) && xml_local_name(selector.local);
    if (!direct_index && (named_origin || children || (child && core_name(selector.local, "*"))))
    {
        return xml_set_list_origin(*out.object, value, selector);
    }
    if (element_origin || text || comments || instructions)
    {
        // EN: A filtered list can insert a supplied node, without creating a named element.
        // RU: Выборка может вставить переданный узел без создания именованного элемента.
        XmlName insertion = XmlName();
        fvm_value_string(&insertion.local, "*");
        insertion.uri = object(0);
        return xml_set_list_origin(*out.object, value, insertion);
    }
    return FVM_OK;
}


/* [GC:] EN: Forward a missing XML method on simple content to the String receiver.
 * RU: Вызвать отсутствующий метод простого XML на строковом представлении. */
FVM_Result XmlOperation::call_simple_string(FVM_Object &value, const FVM_Value &name, size_t count,
                                           const FVM_Value *args, FVM_Value &out)
{
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    const bool list = value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST;
    if (string_member_arity(name) != FVM_AVM2_NO_METHOD && (!list || value.indexed.size() == 1))
    {
        FVM_Object &item = list ? *value.indexed.begin()->second.object : value;
        XmlName key = XmlName();
        key.local = name;
        int present = 0;
        FVM_Result result = xml_has_name(item, resolve_xml_name(key, frame_.default_xml_uri()), work, present);
        bool complex = false;
        if (result == FVM_OK && !present)
        {
            result = xml_complex_content(item, work, complex);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *node = xml_node(item);
        const unsigned int kind = node ? fvm_xml::kind(fvm_xml::state(value.owner, node)) : FVM_XML_TEXT;
        if (!present && !complex && kind != FVM_XML_COMMENT && kind != FVM_XML_INSTRUCTION)
        {
            FVM_NativeCallGuard guard(value.owner);
            FVM_Value text;
            result = xml_format(item, false, work, text);
            return result == FVM_OK ? frame_.call_string(text, name, count, args, out) : result;
        }
    }
    return raise_error(value.owner, NativeTypeError, "XML property is not callable", FVM_AVM2_NONCALLABLE_ERROR);
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::selection_name(const FVM_Value &key, bool attribute, XmlName &out, bool numeric)
{
    XmlName selected = XmlName();
    if (!xml_qname(frame_.script_.context, key, selected))
    {
        selected.local = key;
        selected.indexed = numeric;
        if (!numeric || key.type != FVM_VALUE_NUMBER)
        {
            const FVM_Result result = frame_.coerce_operand(selected.local, StringType, FVM_AVM2_NO_CLASS, true);
            if (result != FVM_OK)
            {
                return result;
            }
            if (fvm_value_string_size(&selected.local) && selected.local.string[0] == '@')
            {
                fvm_value_string_bytes(&selected.local, selected.local.string + 1,
                                       fvm_value_string_size(&selected.local) - 1);
                selected.attribute = true;
            }
        }
    }
    selected.attribute = selected.attribute || attribute;
    out = resolve_xml_name(selected, frame_.default_xml_uri());
    return FVM_OK;
}
}
