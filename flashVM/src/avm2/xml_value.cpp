/* Copyright (c) 2026 bhgv
 * [GC:] EN: Create managed AS3 XML and XMLList values and parse their input.
 * RU: Создавать управляемые XML и XMLList AS3 и разбирать их входные данные.
 */
#include "xml_value.hpp"
#include "activation.hpp"
#include "host_bindings.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/xml/xml_internal.hpp"

#define FVM_AVM2_XML_MULTIPLE_ROOTS 1088U /* XML requires one top-level node. / XML требует один корневой узел. */
#define FVM_AVM2_XML_MALFORMED 1090U     /* Initial parse failure category. / Ошибка синтаксиса XML. */

namespace fvm_avm2
{
namespace
{
using fvm_xml::object;
const char WrapperKey[] = "avm2View"; /* [GC:] Canonical wrapper rooted by its private tree node. */


/* [GC:] EN: Create an XML value carrying a retained node or managed value.
 * RU: Создать XML с удерживаемым узлом или управляемым значением. */
FVM_Result make_value(FVM_Context *context, const FVM_Value &data, FVM_Object *&out)
{
    const FVM_Result result = fvm_object_create(context, &out);
    if (result == FVM_OK)
    {
        out->resource_kind = FVM_RESOURCE_AVM2_XML;
        out->resource_result = data;
        out->resource_result_valid = true;
    }
    return result;
}


/* [GC:] EN: Parse managed source into an unpublished document and publish an XML or XMLList.
 * RU: Разобрать source во временный документ и опубликовать XML или XMLList. */
FVM_Result parse(FVM_Context *context, const FVM_Value &source, const FVM_Value &uri, bool list, FVM_Value &out)
{
    FVM_NativeCallGuard guard(context);
    FVM_Object *document = 0;
    FVM_Result result = fvm_xml::make_node(context, 0, 0, FVM_XML_DOCUMENT, object(0), &document);
    int status = 0;
    if (result == FVM_OK)
    {
        const FVM_XmlSettings settings = context->xml_settings;
        result = fvm_xml::parse_into(context, document, 0, source, settings.ignore_whitespace, status, &settings);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (status)
    {
        return raise_error(context, NativeTypeError, "Malformed XML", FVM_AVM2_XML_MALFORMED);
    }
    const fvm_xml::Slots &children = fvm_xml::state(context, document)->indexed;
    if (fvm_value_string_size(&uri))
    {
        for (fvm_xml::Slots::const_iterator i = children.begin(); i != children.end(); ++i)
        {
            FVM_Object *node = i->second.object;
            FVM_Object *attrs = fvm_xml::edge(node, "attributes");
            if (attrs && fvm_xml::kind(fvm_xml::state(context, node)) == FVM_XML_ELEMENT &&
                attrs->properties.find("xmlns") == attrs->properties.end())
            {
                result = fvm_xml::store_text(context, attrs, "xmlns", uri.string, fvm_value_string_size(&uri));
                if (result != FVM_OK)
                {
                    return result;
                }
            }
        }
    }
    // EN: The parser container has no public identity or inherited bindings.
    // RU: Контейнер парсера не имеет публичной идентичности или пространств.
    for (fvm_xml::Slots::const_iterator i = children.begin(); i != children.end(); ++i)
    {
        FVM_Object *data = fvm_xml::state(context, i->second.object);
        data->properties.find("parent")->second = object(0);
    }
    FVM_Object *value = 0;
    if (list)
    {
        result = xml_make_list(context, value);
        if (result == FVM_OK)
        {
            value->resource_result_valid = true;
        }
        for (fvm_xml::Slots::const_iterator i = children.begin(); result == FVM_OK && i != children.end(); ++i)
        {
            FVM_Object *item = 0;
            result = xml_wrap_node(context, i->second.object, item);
            if (result == FVM_OK)
            {
                result = xml_list_add(*value, item);
            }
        }
    }
    else if (children.size() > 1)
    {
        return raise_error(context, NativeTypeError, "XML requires a single root", FVM_AVM2_XML_MULTIPLE_ROOTS);
    }
    else
    {
        FVM_Object *node = children.empty() ? 0 : children.begin()->second.object;
        if (!node)
        {
            FVM_Value empty;
            fvm_value_string(&empty, "");
            result = fvm_xml::make_node(context, 0, 0, FVM_XML_TEXT, empty, &node);
        }
        if (result == FVM_OK)
        {
            result = xml_wrap_node(context, node, value);
        }
    }
    if (result == FVM_OK)
    {
        out = object(value);
    }
    return result;
}


/* [GC:] EN: Copy the node of an XML value or its attribute text, without sharing writable storage.
 * Work charges each copied node to the calling frame.
 * RU: Скопировать узел XML или текст атрибута с отдельным хранилищем.
 * Бюджет work учитывает копируемые узлы. */
FVM_Result clone(FVM_Object &source, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Context *context = source.owner;
    FVM_NativeCallGuard guard(context);
    FVM_Object *value = 0;
    FVM_Object *node = xml_node(source);
    FVM_Result result = FVM_OK;
    if (node)
    {
        FVM_Object *copy = 0;
        result = fvm_xml::clone_node(context, node, true, &copy, work, 0);
        if (result == FVM_OK && fvm_xml::kind(fvm_xml::state(context, node)) == FVM_XML_ELEMENT)
        {
            FVM_Object *parent = fvm_xml::edge(fvm_xml::state(context, node), "parent");
            result = fvm_xml::namespace_bindings(parent, true, fvm_xml::edge(copy, "attributes")->properties, work);
        }
        if (result == FVM_OK)
        {
            result = xml_wrap_node(context, copy, value);
        }
    }
    else
    {
        result = xml_wrap_attribute(context, source.resource_result, value);
        if (result == FVM_OK)
        {
            value->indexed = source.indexed;
        }
    }
    if (result == FVM_OK)
    {
        out = object(value);
    }
    return result;
}
}


/* EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
bool xml_value(FVM_Context *context, const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == context &&
        (value.object->resource_kind == FVM_RESOURCE_AVM2_XML || value.object->resource_kind == FVM_RESOURCE_AVM2_XML_LIST);
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_wrap_node(FVM_Context *context, FVM_Object *node, FVM_Object *&out)
{
    FVM_ObjectRootScope root(context, node);
    out = fvm_xml::edge(node, WrapperKey);
    if (out)
    {
        return FVM_OK;
    }
    const FVM_Result result = make_value(context, object(node), out);
    if (result == FVM_OK)
    {
        node->properties[WrapperKey] = object(out);
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_wrap_attribute(FVM_Context *context, const FVM_Value &value, FVM_Object *&out)
{
    return make_value(context, value, out);
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_make_list(FVM_Context *context, FVM_Object *&list)
{
    const FVM_Result result = fvm_object_create(context, &list);
    if (result == FVM_OK)
    {
        list->resource_kind = FVM_RESOURCE_AVM2_XML_LIST;
    }
    return result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_concat(FVM_Object &left, FVM_Object &right, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Object *list = 0;
    const FVM_Result created = xml_make_list(left.owner, list);
    if (created != FVM_OK)
    {
        return created;
    }
    FVM_ObjectRootScope retained(left.owner, list);
    FVM_Object *const operands[] = {&left, &right};
    for (size_t side = 0; side < sizeof(operands) / sizeof(operands[0]); ++side)
    {
        const FVM_Object &operand = *operands[side];
        const bool multiple = operand.resource_kind == FVM_RESOURCE_AVM2_XML_LIST;
        const size_t count = multiple ? operand.indexed.size() : 1;
        for (size_t i = 0; i < count; ++i)
        {
            const FVM_Result budget = work.step();
            if (budget != FVM_OK)
            {
                return budget;
            }
            FVM_Object *item = multiple ? operand.indexed.find(i)->second.object : operands[side];
            const FVM_Result result = xml_list_add(*list, item);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    list->resource_result_valid = true;
    out = object(list);
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_copy(FVM_Object &value, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        return clone(value, work, out);
    }
    FVM_Object *list = 0;
    FVM_Result result = xml_make_list(value.owner, list);
    FVM_ObjectRootScope retained(value.owner, list);
    for (fvm_xml::Slots::const_iterator i = value.indexed.begin(); result == FVM_OK && i != value.indexed.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            break;
        }
        FVM_Value copy;
        result = clone(*i->second.object, work, copy);
        if (result == FVM_OK)
        {
            result = xml_list_add(*list, copy.object);
        }
    }
    if (result == FVM_OK)
    {
        list->resource_result_valid = true;
        out = object(list);
    }
    return result;
}


/* EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_list_add(FVM_Object &list, FVM_Object *entry)
{
    if (list.indexed.size() >= FVM_XML_MAX_NODES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t index = list.indexed.size();
    list.indexed[index] = object(entry);
    return FVM_OK;
}


/* EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Object *xml_node(const FVM_Object &value)
{
    return value.resource_kind == FVM_RESOURCE_AVM2_XML && value.resource_result.type == FVM_VALUE_OBJECT ?
        value.resource_result.object : 0;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::construct(GlobalNative id, size_t count, const FVM_Value *args, bool copy, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > 1)
    {
        return raise_error(context, NativeArgumentError, "XML constructor takes at most one value",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool list = id == NativeXmlList;
    if (count && xml_value(context, args[0]))
    {
        FVM_Object &source = *args[0].object;
        if (list)
        {
            if (source.resource_kind == FVM_RESOURCE_AVM2_XML_LIST && !copy)
            {
                out = args[0];
                return FVM_OK;
            }
            FVM_Object *value = 0;
            FVM_Result result = xml_make_list(context, value);
            if (result == FVM_OK && source.resource_kind == FVM_RESOURCE_AVM2_XML_LIST)
            {
                value->indexed = source.indexed;
            }
            else if (result == FVM_OK)
            {
                result = xml_list_add(*value, &source);
            }
            if (result == FVM_OK)
            {
                value->resource_result_valid = true;
                out = object(value);
            }
            return result;
        }
        if (source.resource_kind == FVM_RESOURCE_AVM2_XML || source.indexed.size() == 1)
        {
            FVM_Object &item = source.resource_kind == FVM_RESOURCE_AVM2_XML ? source : *source.indexed.begin()->second.object;
            if (copy)
            {
                return clone(item, frame_.script_.work, out);
            }
            out = object(&item);
            return FVM_OK;
        }
        return raise_error(context, NativeTypeError, "XML requires a single root", FVM_AVM2_XML_MULTIPLE_ROOTS);
    }
    fvm_detail::vector<FVM_Value> source(1);
    FVM_ValueVectorRootScope roots(context, source);
    if (!count || args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED)
    {
        fvm_value_string(&source[0], "");
    }
    else
    {
        source[0] = args[0];
        const FVM_Result result = frame_.coerce_operand(source[0], StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return parse(context, source[0], frame_.default_xml_uri(), list, out);
}
}
