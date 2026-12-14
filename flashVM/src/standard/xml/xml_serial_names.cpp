/* Copyright (c) 2026 bhgv
 * EN: Give private E4X names a spelling for output without adding declarations to the XML tree.
 * RU: Выбирать написание закрытых имён E4X при записи без изменения объявлений дерева.
 */
#include "xml_serial_names.hpp"
#include "../../core/value_compare.hpp"
#include "flashvm/property.h"
#include <cstdio>
#include <cstring>

namespace fvm_xml
{
namespace
{
typedef fvm_detail::string Text; /* Owned spelling of a name or declaration. */
const char Default[] = "xmlns";  /* Default namespace declaration. */
const char Named[] = "xmlns:";   /* Prefix of a named namespace declaration. */


/* EN: Join a declaration and suffix, excluding the terminating byte.
 * RU: Соединить ключ объявления и суффикс без завершающего нуля. */
Text joined(const char *lead, size_t width, const char *suffix, size_t size)
{
    fvm_detail::vector<char> bytes(width + size);
    if (width)
    {
        std::memcpy(bytes.begin(), lead, width);
    }
    if (size)
    {
        std::memcpy(bytes.begin() + width, suffix, size);
    }
    return Text(bytes.empty() ? "" : bytes.begin(), bytes.size());
}


/* EN: Check whether key names a namespace declaration.
 * RU: Проверить, обозначает ли ключ объявление пространства. */
bool declaration(const Text &key)
{
    return key == Default || (key.size() >= sizeof(Named) && !std::memcmp(key.c_str(), Named, sizeof(Named) - 1));
}


/* [GC:] EN: Resolve the nearest physical declaration for an E4X spelling.
 * Return a URI only when that declaration is private to the internal tree representation.
 * RU: Найти ближайшее физическое объявление имени E4X. Вернуть URI, если
 * объявление относится только к внутреннему представлению дерева. */
FVM_Result retained_uri(FVM_Object *node, const Text &key, FVM_ExecutionWorkScope &work, FVM_Value &uri)
{
    fvm_value_undefined(&uri);
    for (unsigned int depth = 0; node && depth <= FVM_XML_MAX_DEPTH; ++depth)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const FVM_Object *attributes = edge(node, "attributes");
        const Properties::const_iterator prior = attributes->properties.find(key);
        if (prior != attributes->properties.end())
        {
            if (name_binding(*attributes, key))
            {
                uri = prior->second;
            }
            return FVM_OK;
        }
        node = edge(state(node->owner, node), "parent");
    }
    return FVM_OK;
}


/* EN: Select a declaration for uri in emitted scope, generating a free prefix if needed.
 * allow_default permits the Flash serializer's implicit default prefix.
 * RU: Выбрать объявление URI в выведенной области или свободный префикс.
 * allow_default разрешает неявный префикс по умолчанию в выводе Flash. */
FVM_Result output_binding(const FVM_Value &uri, bool allow_default, FVM_ExecutionWorkScope &work,
                          Properties &scope, Properties &generated, Text &out)
{
    for (Properties::const_iterator i = scope.begin(); i != scope.end(); ++i)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if ((allow_default || i->first != Default) && fvm_values_strict_equal(i->second, uri))
        {
            out = i->first;
            return FVM_OK;
        }
    }
    if (allow_default && scope.find(Default) == scope.end())
    {
        out = Default;
    }
    else
    {
        for (unsigned int i = 0; i <= FVM_XML_MAX_NODES; ++i)
        {
            const FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            char key[32];
            const int length = std::sprintf(key, "xmlns:ns%u", i);
            Text candidate(key, static_cast<size_t>(length));
            if (scope.find(candidate) == scope.end())
            {
                out = candidate;
                break;
            }
        }
    }
    if (out.empty() || scope.size() >= FVM_XML_MAX_NODES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    generated[out] = uri;
    scope[out] = uri;
    return FVM_OK;
}


/* [GC:] EN: Write one physical spelling using its current output declaration.
 * RU: Подготовить одно физическое написание по текущему объявлению вывода. */
FVM_Result spelling(FVM_Object &node, const Text &key, bool attribute, bool allow_default,
                    FVM_ExecutionWorkScope &work, Properties &scope, Properties &generated,
                    Text &output, bool &rewritten)
{
    output = key;
    if (attribute && !std::memchr(key.c_str(), ':', key.size()))
    {
        return FVM_OK;
    }
    const char *colon = static_cast<const char *>(std::memchr(key.c_str(), ':', key.size()));
    const size_t width = colon ? static_cast<size_t>(colon - key.c_str()) : 0;
    const Text physical = colon ? joined(Named, sizeof(Named) - 1, key.c_str(), width) : Text(Default);
    FVM_Value uri;
    FVM_Result result = retained_uri(&node, physical, work, uri);
    if (result != FVM_OK || uri.type != FVM_VALUE_STRING)
    {
        return result;
    }
    Text selected;
    result = output_binding(uri, allow_default, work, scope, generated, selected);
    if (result == FVM_OK)
    {
        const size_t local = colon ? width + 1 : 0;
        if (selected == Default)
        {
            output = Text(key.c_str() + local, key.size() - local);
        }
        else
        {
            const Text prefix = joined(selected.c_str() + sizeof(Named) - 1,
                selected.size() - (sizeof(Named) - 1), ":", 1);
            output = joined(prefix.c_str(), prefix.size(), key.c_str() + local, key.size() - local);
        }
        rewritten = true;
    }
    return result;
}
}


/* [GC:] EN/RU: See xml_serial_names.hpp. / См. xml_serial_names.hpp. */
FVM_Result serial_names(FVM_Object &node, const Text &label, const Properties &ancestors,
                        bool detached, FVM_ExecutionWorkScope &work, SerialNames &out)
{
    const FVM_Object &fields = *edge(&node, "attributes");
    Properties exposed;
    bool private_binding = false;
    for (Properties::const_iterator i = fields.properties.begin(); i != fields.properties.end(); ++i)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        if (name_binding(fields, i->first))
        {
            private_binding = true;
            continue;
        }
        const PropertyFlags::const_iterator flags = fields.attributes.find(i->first);
        if (flags == fields.attributes.end() || !(flags->second & FVM_PROPERTY_DONT_ENUM))
        {
            exposed[i->first] = i->second;
        }
    }
    FVM_Result result = FVM_OK;
    if (detached)
    {
        result = namespace_bindings(edge(state(node.owner, &node), "parent"), true, exposed, work, true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    for (Properties::const_iterator i = ancestors.begin(); i != ancestors.end(); ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        out.bindings[i->first] = i->second;
    }
    for (Properties::const_iterator i = exposed.begin(); i != exposed.end(); ++i)
    {
        if (declaration(i->first))
        {
            if (out.bindings.size() >= FVM_XML_MAX_NODES && out.bindings.find(i->first) == out.bindings.end())
            {
                return FVM_OUT_OF_MEMORY;
            }
            out.bindings[i->first] = i->second;
        }
    }
    Properties generated;
    bool rename_element = false;
    result = spelling(node, label, false, true, work, out.bindings, generated, out.label, rename_element);
    bool renamed = private_binding || rename_element;
    for (Properties::const_iterator i = exposed.begin(); result == FVM_OK && i != exposed.end(); ++i)
    {
        if (!declaration(i->first))
        {
            Text key;
            const char *colon = static_cast<const char *>(std::memchr(i->first.c_str(), ':', i->first.size()));
            const bool collision = colon && exposed.find(Text(colon + 1)) != exposed.end();
            result = spelling(node, i->first, true, !rename_element && !collision, work, out.bindings, generated, key, renamed);
            if (result == FVM_OK)
            {
                out.properties[key] = i->second;
            }
        }
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (!renamed)
    {
        out.properties.swap(exposed);
        return FVM_OK;
    }
    for (Properties::const_iterator i = exposed.begin(); i != exposed.end(); ++i)
    {
        if (declaration(i->first))
        {
            out.properties[i->first] = i->second;
        }
    }
    for (Properties::const_iterator i = generated.begin(); i != generated.end(); ++i)
    {
        out.properties[i->first] = i->second;
    }
    return FVM_OK;
}
}
