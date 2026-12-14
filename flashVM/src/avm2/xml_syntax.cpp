/* Copyright (c) 2026 bhgv
 * [GC:] EN: Render E4X values as text or XML, and escape literal interpolations.
 * RU: Форматировать E4X как текст или XML и экранировать подстановки в литералах.
 */
#include "xml_value.hpp"
#include "activation.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{
typedef fvm_detail::vector<char> Text; /* Temporary counted UTF-8 output. */


/* EN: Append known bytes within the shared XML output limit.
 * RU: Добавить байты в пределах общего предела результата XML. */
FVM_Result append(Text &text, const char *bytes, size_t size)
{
    if (size > FVM_XML_MAX_BYTES - text.size())
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (size)
    {
        const size_t old = text.size();
        text.resize(old + size);
        std::memcpy(text.begin() + old, bytes, size);
    }
    return FVM_OK;
}


/* EN: Add a counted string, escaping the characters significant to its XML position.
 * RU: Добавить строку с экранированием символов, значимых в данной позиции XML. */
FVM_Result escape_string(const FVM_Value &value, bool attribute, Text &text)
{
    const size_t size = fvm_value_string_size(&value);
    if (size > FVM_XML_MAX_BYTES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    size_t start = 0;
    for (size_t i = 0; i < size; ++i)
    {
        const char ch = value.string[i];
        const char *entity = ch == '&' ? "&amp;" : ch == '<' ? "&lt;" : ch == '>' && !attribute ? "&gt;" :
            attribute && ch == '"' ? "&quot;" : attribute && ch == '\n' ? "&#xA;" :
            attribute && ch == '\r' ? "&#xD;" : attribute && ch == '\t' ? "&#x9;" : 0;
        if (entity)
        {
            FVM_Result result = append(text, value.string + start, i - start);
            if (result == FVM_OK)
            {
                result = append(text, entity, std::strlen(entity));
            }
            if (result != FVM_OK)
            {
                return result;
            }
            start = i + 1;
        }
    }
    return append(text, value.string + start, size - start);
}


/* EN: Test whether an XML wrapper has an element node.
 * RU: Проверить, хранит ли обёртка XML узел элемента. */
bool element(FVM_Object &value)
{
    FVM_Object *node = xml_node(value);
    return node && fvm_xml::kind(fvm_xml::state(value.owner, node)) == FVM_XML_ELEMENT;
}


/* EN: Inspect a single XML wrapper for element children under its caller's budget.
 * RU: Проверить дочерние элементы одной обёртки XML с учётом бюджета вызывающего. */
FVM_Result element_children(FVM_Object &item, FVM_ExecutionWorkScope &work, bool &complex)
{
    FVM_Object *node = xml_node(item);
    FVM_Object *data = node ? fvm_xml::state(item.owner, node) : 0;
    complex = false;
    if (data)
    {
        for (fvm_xml::Slots::const_iterator i = data->indexed.begin(); i != data->indexed.end(); ++i)
        {
            const FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (fvm_xml::kind(fvm_xml::state(item.owner, i->second.object)) == FVM_XML_ELEMENT)
            {
                complex = true;
                break;
            }
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Append text or markup for one rooted item, charging child inspection to work.
 * RU: Добавить текст или разметку одного удерживаемого узла с учётом работы обхода. */
FVM_Result item_text(FVM_Object &value, bool markup, FVM_ExecutionWorkScope &work, Text &out)
{
    FVM_Context *context = value.owner;
    FVM_Object *node = xml_node(value);
    if (!node)
    {
        const FVM_Value &attribute = value.resource_result;
        return markup ? escape_string(attribute, true, out) :
            append(out, attribute.string, fvm_value_string_size(&attribute));
    }
    FVM_Object *data = fvm_xml::state(context, node);
    const fvm_xml::Slots &children = data->indexed;
    const unsigned int type = fvm_xml::kind(data);
    markup = markup || type == FVM_XML_COMMENT || type == FVM_XML_INSTRUCTION;
    if (!markup && type == FVM_XML_TEXT)
    {
        const FVM_Value text = fvm_xml::label(data);
        return append(out, text.string, fvm_value_string_size(&text));
    }
    if (!markup)
    {
        const FVM_Result result = element_children(value, work, markup);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (markup)
    {
        FVM_Value serialized;
        const FVM_Result result = fvm_xml::stringify_tree(context, node, &serialized);
        return result == FVM_OK ? append(out, serialized.string, fvm_value_string_size(&serialized)) : result;
    }
    for (fvm_xml::Slots::const_iterator i = children.begin(); i != children.end(); ++i)
    {
        FVM_Object *child = fvm_xml::state(context, i->second.object);
        if (fvm_xml::kind(child) != FVM_XML_TEXT)
        {
            continue;
        }
        const FVM_Value text = fvm_xml::label(child);
        const FVM_Result result = append(out, text.string, fvm_value_string_size(&text));
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Publish a managed string from borrowed text bytes.
 * RU: Выдать управляемую строку из временных байтов text. */
FVM_Result result_string(FVM_Context *context, const Text &text, FVM_Value &out)
{
    const FVM_Result result = fvm_value_string_bytes(&out, text.empty() ? "" : text.begin(), text.size());
    return fvm_native_result(context, result, &out);
}
}


/* EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_complex_content(FVM_Object &value, FVM_ExecutionWorkScope &work, bool &complex)
{
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        return element_children(value, work, complex);
    }
    const fvm_xml::Slots &items = value.indexed;
    if (items.size() == 1)
    {
        return element_children(*items.begin()->second.object, work, complex);
    }
    complex = false;
    for (fvm_xml::Slots::const_iterator i = items.begin(); !complex && i != items.end(); ++i)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        complex = element(*i->second.object);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result xml_format(FVM_Object &value, bool markup, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_NativeCallGuard guard(value.owner);
    Text text;
    FVM_Result result = FVM_OK;
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        result = item_text(value, markup, work, text);
    }
    else
    {
        const fvm_xml::Slots &items = value.indexed;
        if (!markup && items.size() > 1)
        {
            result = xml_complex_content(value, work, markup);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        for (fvm_xml::Slots::const_iterator i = items.begin(); result == FVM_OK && i != items.end(); ++i)
        {
            result = work.step();
            // EN: Flash separates XMLList entries even with compact node formatting.
            // RU: Flash разделяет элементы XMLList даже при компактной записи узлов.
            if (result == FVM_OK && markup && i->first != 0)
            {
                result = append(text, "\n", 1);
            }
            if (result == FVM_OK)
            {
                FVM_Object &item = *i->second.object;
                FVM_Object *data = fvm_xml::state(value.owner, xml_node(item));
                const bool special = data && (fvm_xml::kind(data) == FVM_XML_COMMENT ||
                    fvm_xml::kind(data) == FVM_XML_INSTRUCTION);
                if (markup || !special || items.size() == 1)
                {
                    result = item_text(item, markup, work, text);
                }
            }
        }
    }
    return result == FVM_OK ? result_string(value.owner, text, out) : result;
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::escape(const FVM_Value &source, bool attribute, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (!attribute && xml_value(context, source))
    {
        return xml_format(*source.object, true, frame_.script_.work, out);
    }
    FVM_Value value = source;
    const FVM_Result converted = frame_.coerce_operand(value, StringType, FVM_AVM2_NO_CLASS, true);
    if (converted != FVM_OK)
    {
        return converted;
    }
    Text text;
    const FVM_Result result = escape_string(value, attribute, text);
    return result == FVM_OK ? result_string(context, text, out) : result;
}
}
