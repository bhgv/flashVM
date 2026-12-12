/* Copyright (c) 2026 bhgv
 * EN: Serialize native XML trees and look up inherited namespace declarations.
 * RU: Запись нативных деревьев XML и поиск унаследованных пространств имён.
 */
#include "xml_internal.hpp"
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


/* [GC:] EN: Write escaped XML while retaining a caller-owned tree through coercions.
 * RU: Записывать XML с экранированием, удерживая дерево при преобразованиях значений. */
class Writer
{
    FVM_Context *context_;              /* Owner of the rendered objects and result string. */
    FVM_ExecutionWorkScope work_;        /* Shared work budget across nested writes and coercions. */
    fvm_detail::vector<char> text_;     /* Owned bounded output bytes. */
    bool from_tree_;                    /* Read labels directly for private AVM2 trees. */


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


    /* EN: Append one escaped value after AVM1 string conversion.
     * RU: Преобразовать значение в строку AVM1 и добавить с экранированием. */
    FVM_Result value(const FVM_Value &input, bool escape)
    {
        FVM_Value string;
        FVM_Result result = fvm_exec_to_string(context_, &input, &string);
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t size = fvm_string_size(string);
        if (!escape)
        {
            return append(string.string, size);
        }
        size_t begin = 0;
        for (size_t i = 0; result == FVM_OK && i < size; ++i)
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
                replacement = "&gt;";
                break;
            case '"':
                replacement = "&quot;";
                break;
            case '\'':
                replacement = "&apos;";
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
    FVM_Result attributes(FVM_Object *owner)
    {
        if (!owner || owner->owner != context_)
        {
            return FVM_OK;
        }
        const Properties snapshot = owner->properties;
        for (Properties::const_iterator i = snapshot.begin(); i != snapshot.end(); ++i)
        {
            const fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags =
                owner->attributes.find(i->first);
            if (flags != owner->attributes.end() && (flags->second & FVM_PROPERTY_DONT_ENUM))
            {
                continue;
            }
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
                result = value(i->second, true);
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
    FVM_Result children(const Slots &snapshot, unsigned int depth)
    {
        for (unsigned long i = 0; i < snapshot.size(); ++i)
        {
            const Slots::const_iterator child = snapshot.find(i);
            if (child == snapshot.end() || child->second.type != FVM_VALUE_OBJECT)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const FVM_Result result = write(child->second.object, depth + 1);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return FVM_OK;
    }


    /* [GC:] EN: Emit one node's representation at the current depth.
     * RU: Записать один узел на текущей глубине. */
    FVM_Result write(FVM_Object *node, unsigned int depth)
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
            return result == FVM_OK ? value(text, true) : result;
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
            return children(snapshot, depth);
        }
        if (result == FVM_OK)
        {
            result = fvm_exec_to_string(context_, &name, &string);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const fvm_detail::string key(string.string, fvm_string_size(string));
        result = append("<", 1);
        if (result == FVM_OK)
        {
            result = append(key.c_str(), key.size());
        }
        if (result == FVM_OK)
        {
            result = attributes(edge(node, "attributes"));
        }
        if (result != FVM_OK || snapshot.empty())
        {
            return result == FVM_OK ? append(" />", 3) : result;
        }
        result = append(">", 1);
        if (result == FVM_OK)
        {
            result = children(snapshot, depth);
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
    Writer(FVM_Context *context, bool from_tree) : context_(context), work_(context), from_tree_(from_tree)
    {
    }


    /* [GC:] EN: Publish a counted string result that outlives the writer.
     * RU: Выдать строку заданной длины, живущую после завершения записи. */
    FVM_Result run(FVM_Object *node, FVM_Value *out)
    {
        FVM_Result result = write(node, 0);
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
