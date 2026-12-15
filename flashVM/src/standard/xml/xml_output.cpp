/* Copyright (c) 2026 bhgv
 * EN: Serialize native XML trees and look up inherited namespace declarations.
 * RU: Запись нативных деревьев XML и поиск унаследованных пространств имён.
 */
#include "xml_internal.hpp"
#include "xml_serial_names.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/execution.h"
#include "flashvm/property.h"
#include <cstring>

namespace fvm_xml
{
namespace
{


/* EN: Match an owned name against counted bytes. / RU: Сравнить имя с байтами заданной длины. */
bool equals(const fvm_detail::string &key, const FVM_Value &text)
{
    return text.type == FVM_VALUE_STRING && key.size() == fvm_string_size(text) &&
        !std::memcmp(key.c_str(), text.string, key.size());
}


/* EN: Match XML whitespace for pretty-printed text nodes.
 * RU: Распознать XML-пробел в форматируемом текстовом узле. */
bool whitespace(char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}


/* [GC:] EN: Write escaped XML while retaining a caller-owned tree through coercions.
 * RU: Записывать XML с экранированием, удерживая дерево при преобразованиях значений. */
class Writer
{
    FVM_Context *context_;              /* Owner of the rendered objects and result string. */
    FVM_ExecutionWorkScope work_;        /* Shared work budget across nested writes and coercions. */
    fvm_detail::vector<char> text_;     /* Owned bounded output bytes. */
    bool from_tree_;                    /* Read labels directly for private AVM2 trees. */
    bool pretty_;                       /* Whether to insert E4X line breaks and indentation. */
    size_t width_;                      /* Spaces per level, clamped to the output limit. */


    /* [GC:] EN: Read the parsed label or the public AVM1 property selected by member.
     * RU: Прочитать разобранную метку или публичное свойство member из AVM1. */
    FVM_Result read_label(FVM_Object *node, const FVM_Object *data, const char *member, FVM_Value &out)
    {
        if (from_tree_)
        {
            out = label(data);
            return FVM_OK;
        }
        return fvm_object_get(context_, node, member, &out);
    }


    /* EN: Append literal bytes or fail before exceeding the output envelope.
     * RU: Добавить байты или остановиться до превышения предела размера. */
    FVM_Result append(const char *text, size_t count)
    {
        if (count > FVM_XML_MAX_BYTES - text_.size())
        {
            return FVM_UNSUPPORTED;
        }
        for (size_t i = 0; i < count; ++i)
        {
            text_.push_back(text[i]);
        }
        return FVM_OK;
    }


    /* EN: Start a child or closing tag at the given tree level.
     * RU: Начать ребёнка или закрывающий тег на заданном уровне. */
    FVM_Result newline(unsigned int depth)
    {
        const size_t count = width_ * depth;
        if (count >= FVM_XML_MAX_BYTES - text_.size())
        {
            return FVM_UNSUPPORTED;
        }
        text_.push_back('\n');
        for (size_t i = 0; i < count; ++i)
        {
            text_.push_back(' ');
        }
        return FVM_OK;
    }


    /* EN: Append one escaped value after string conversion.
     * RU: Преобразовать значение в строку AVM1 и добавить с экранированием. */
    FVM_Result value(const FVM_Value &input, bool escape, bool attribute = false)
    {
        FVM_Value string;
        FVM_Result result = fvm_exec_to_string(context_, &input, &string);
        if (result != FVM_OK)
        {
            return result;
        }
        size_t size = fvm_string_size(string);
        size_t begin = 0;
        if (pretty_ && escape && !attribute)
        {
            while (begin < size && whitespace(string.string[begin]))
            {
                ++begin;
            }
            while (size > begin && whitespace(string.string[size - 1]))
            {
                --size;
            }
        }
        if (!escape)
        {
            return append(string.string, size);
        }
        for (size_t i = begin; result == FVM_OK && i < size; ++i)
        {
            const char *replacement = 0;
            switch (string.string[i])
            {
            case '&':
                replacement = "&amp;";
                break;
            case '<':
                replacement = "&lt;";
                break;
            case '>':
                replacement = from_tree_ && attribute ? 0 : "&gt;";
                break;
            case '"':
                replacement = !from_tree_ || attribute ? "&quot;" : 0;
                break;
            case '\'':
                replacement = from_tree_ ? 0 : "&apos;";
                break;
            case '\n':
                replacement = from_tree_ && attribute ? "&#xA;" : 0;
                break;
            case '\r':
                replacement = from_tree_ && attribute ? "&#xD;" : 0;
                break;
            case '\t':
                replacement = from_tree_ && attribute ? "&#x9;" : 0;
                break;
            }
            if (replacement)
            {
                result = append(string.string + begin, i - begin);
                if (result == FVM_OK)
                {
                    result = append(replacement, std::strlen(replacement));
                }
                begin = i + 1;
            }
        }
        return result == FVM_OK ? append(string.string + begin, size - begin) : result;
    }


    /* [GC:] EN: Snapshot enumerable attributes before coercion callbacks.
     * RU: Скопировать перечислимые атрибуты до вызовов преобразования. */
    FVM_Result attributes(const Properties &snapshot)
    {
        for (Properties::const_iterator i = snapshot.begin(); i != snapshot.end(); ++i)
        {
            FVM_Result result = work_.step();
            if (result == FVM_OK)
            {
                result = append(" ", 1);
            }
            if (result == FVM_OK)
            {
                result = append(i->first.c_str(), i->first.size());
            }
            if (result == FVM_OK)
            {
                result = append("=\"", 2);
            }
            if (result == FVM_OK)
            {
                result = value(i->second, true, true);
            }
            if (result == FVM_OK)
            {
                result = append("\"", 1);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return FVM_OK;
    }


    /* [GC:] EN: Emit the captured child order. / RU: Записать сохранённый порядок потомков. */
    FVM_Result children(const Slots &snapshot, unsigned int depth, const Properties &scope, bool indent_children = false)
    {
        for (unsigned long i = 0; i < snapshot.size(); ++i)
        {
            const Slots::const_iterator child = snapshot.find(i);
            if (child == snapshot.end() || child->second.type != FVM_VALUE_OBJECT)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Result result = indent_children ? newline(depth + 1) : FVM_OK;
            if (result == FVM_OK)
            {
                result = write(child->second.object, depth + 1, scope);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return FVM_OK;
    }


    /* EN: Emit a retained E4X comment or processing instruction verbatim.
     * RU: Записать сохранённый комментарий или инструкцию E4X без экранирования. */
    FVM_Result auxiliary(FVM_Object *data, unsigned int type)
    {
        const bool comment = type == FVM_XML_COMMENT;
        FVM_Result result = comment ? append("<!--", 4) : append("<?", 2);
        const Properties::const_iterator head = data->properties.find(FVM_XML_INSTRUCTION_HEAD);
        if (result == FVM_OK && !comment && head != data->properties.end())
        {
            result = value(head->second, false);
        }
        if (result == FVM_OK)
        {
            result = value(label(data), false);
        }
        if (result == FVM_OK && !comment)
        {
            const FVM_Value &body = data->properties.find(FVM_XML_INSTRUCTION_DATA)->second;
            result = append(" ", 1);
            if (result == FVM_OK)
            {
                result = value(body, false);
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
        return comment ? append("-->", 3) : append("?>", 2);
    }


    /* [GC:] EN: Emit one node's representation at the current depth.
     * RU: Записать один узел на текущей глубине. */
    FVM_Result write(FVM_Object *node, unsigned int depth, const Properties &scope)
    {
        FVM_Result result = work_.step();
        if (result != FVM_OK || depth > FVM_XML_MAX_DEPTH)
        {
            return result == FVM_OK ? FVM_UNSUPPORTED : result;
        }
        FVM_Object *data = state(context_, node);
        if (!data)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned int type = kind(data);
        if (type == FVM_XML_TEXT)
        {
            FVM_Value text;
            result = read_label(node, data, "nodeValue", text);
            if (result != FVM_OK)
            {
                return result;
            }
            if (from_tree_ && data->properties.find(FVM_XML_CDATA_MARK) != data->properties.end())
            {
                result = append("<![CDATA[", sizeof("<![CDATA[") - 1);
                if (result == FVM_OK)
                {
                    result = value(text, false);
                }
                return result == FVM_OK ? append("]]>", sizeof("]]>") - 1) : result;
            }
            return value(text, true);
        }
        if (type == FVM_XML_COMMENT || type == FVM_XML_INSTRUCTION)
        {
            return auxiliary(data, type);
        }
        const Slots snapshot = data->indexed;
        if (type == FVM_XML_DOCUMENT)
        {
            const char *const prolog[] = {"xmlDecl", "docTypeDecl"};
            for (size_t i = 0; i < sizeof(prolog) / sizeof(prolog[0]); ++i)
            {
                FVM_Value declaration;
                result = fvm_object_get(context_, node, prolog[i], &declaration);
                if (result == FVM_OK && declaration.type == FVM_VALUE_STRING)
                {
                    result = value(declaration, false);
                }
                if (result != FVM_OK)
                {
                    return result;
                }
            }
        }
        FVM_Value name, string;
        result = read_label(node, data, "nodeName", name);
        if (result == FVM_OK && name.type == FVM_VALUE_NULL)
        {
            return children(snapshot, depth, scope);
        }
        if (result == FVM_OK)
        {
            result = fvm_exec_to_string(context_, &name, &string);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        SerialNames names;
        names.label = fvm_detail::string(string.string, fvm_string_size(string));
        if (from_tree_)
        {
            const fvm_detail::string source = names.label;
            result = serial_names(*node, source, scope, !depth, work_, names);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        else if (const FVM_Object *owner = edge(node, "attributes"))
        {
            if (owner->owner == context_)
            {
                const Properties snapshot_attributes = owner->properties;
                for (Properties::const_iterator i = snapshot_attributes.begin(); i != snapshot_attributes.end(); ++i)
                {
                    const PropertyFlags::const_iterator flag = owner->attributes.find(i->first);
                    if (flag == owner->attributes.end() || !(flag->second & FVM_PROPERTY_DONT_ENUM))
                    {
                        names.properties[i->first] = i->second;
                    }
                }
            }
        }
        const fvm_detail::string &key = names.label;
        result = append("<", 1);
        if (result == FVM_OK)
        {
            result = append(key.c_str(), key.size());
        }
        if (result == FVM_OK)
        {
            result = attributes(names.properties);
        }
        if (result != FVM_OK || snapshot.empty())
        {
            if (result != FVM_OK)
            {
                return result;
            }
            return from_tree_ ? append("/>", 2) : append(" />", 3);
        }
        const bool nested = pretty_ && (snapshot.size() > 1 ||
            kind(state(context_, snapshot.begin()->second.object)) != FVM_XML_TEXT);
        result = append(">", 1);
        if (result == FVM_OK)
        {
            result = children(snapshot, depth, names.bindings, nested);
        }
        if (result == FVM_OK && nested)
        {
            result = newline(depth);
        }
        if (result == FVM_OK)
        {
            result = append("</", 2);
        }
        if (result == FVM_OK)
        {
            result = append(key.c_str(), key.size());
        }
        return result == FVM_OK ? append(">", 1) : result;
    }

  public:


    /* [GC:] EN: Start a bounded write in context. Select private labels for a parsed tree.
     * RU: Начать запись с лимитом в context. Для разобранного дерева использовать закрытые метки. */
    Writer(FVM_Context *context, bool from_tree) : context_(context), work_(context), from_tree_(from_tree),
        pretty_(from_tree && context->xml_settings.pretty_printing), width_(0)
    {
        if (pretty_ && context->xml_settings.pretty_indent > 0)
        {
            width_ = static_cast<size_t>(context->xml_settings.pretty_indent);
            if (width_ > FVM_XML_MAX_BYTES)
            {
                width_ = FVM_XML_MAX_BYTES;
            }
        }
    }


    /* [GC:] EN: Publish a counted string result that outlives the writer.
     * RU: Выдать строку заданной длины, живущую после завершения записи. */
    FVM_Result run(FVM_Object *node, FVM_Value *out)
    {
        const Properties scope;
        FVM_Result result = write(node, 0, scope);
        if (result == FVM_OK)
        {
            result = fvm_value_string_bytes(out, text_.empty() ? "" : text_.begin(), text_.size());
        }
        return fvm_native_result(context_, result, out);
    }
};
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result stringify(FVM_Context *context, FVM_Object *node, FVM_Value *out)
{
    Writer writer(context, false);
    return writer.run(node, out);
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result stringify_tree(FVM_Context *context, FVM_Object *node, FVM_Value *out)
{
    Writer writer(context, true);
    return writer.run(node, out);
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result namespace_value(FVM_Context *context, FVM_Object *node, const FVM_Value &term, bool reverse, FVM_Value *out)
{
    FVM_Value lookup;
    FVM_Result result = fvm_exec_to_string(context, &term, &lookup);
    if (result != FVM_OK)
    {
        return result;
    }
    const fvm_detail::string key(lookup.string, fvm_string_size(lookup));
    fvm_detail::map<fvm_detail::string, bool> seen;
    FVM_ExecutionWorkScope work(context);
    unsigned int depth = 0;
    for (FVM_Object *data = state(context, node); data && depth < FVM_XML_MAX_DEPTH;
         data = state(context, node), ++depth)
    {
        FVM_Object *attributes = edge(node, "attributes");
        if (attributes)
        {
            const Properties snapshot = attributes->properties;
            for (Properties::const_iterator i = snapshot.begin(); i != snapshot.end(); ++i)
            {
                result = work.step();
                if (result != FVM_OK)
                {
                    return result;
                }
                const bool prefixed = i->first.size() > 6 && !std::memcmp(i->first.c_str(), "xmlns:", 6);
                if (!prefixed && i->first != "xmlns")
                {
                    continue;
                }
                const fvm_detail::string prefix(prefixed ? i->first.c_str() + 6 : "");
                if (seen.find(prefix) != seen.end())
                {
                    continue;
                }
                seen[prefix] = true;
                if ((!reverse && key == prefix) || (reverse && equals(key, i->second)))
                {
                    if (!reverse)
                    {
                        return fvm_exec_to_string(context, &i->second, out);
                    }
                    result = fvm_value_string_bytes(out, prefix.c_str(), prefix.size());
                    return fvm_native_result(context, result, out);
                }
            }
        }
        node = edge(data, "parent");
    }
    *out = object(0);
    return FVM_OK;
}
}
