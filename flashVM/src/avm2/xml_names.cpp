/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve E4X names with counted URIs and inherited namespace declarations.
 * RU: Разрешать имена E4X по URI известной длины и унаследованным объявлениям.
 */
#include "xml_names.hpp"
#include "core_members.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../standard/xml/xml_internal.hpp"

namespace fvm_avm2
{
namespace
{
const char Xmlns[] = "xmlns";   /* Lexical default namespace declaration. */
const char Prefix[] = "xmlns:"; /* Start of a prefixed declaration. */
const char XmlUri[] = "http://www.w3.org/XML/1998/namespace"; /* Reserved binding for the xml prefix. */


/* EN: Compare a counted managed string with borrowed lexical bytes.
 * RU: Сравнить управляемую строку с именем заданной длины. */
bool equals(const FVM_Value &value, const char *text, size_t size)
{
    return value.type == FVM_VALUE_STRING && fvm_value_string_size(&value) == size &&
        (!size || !std::memcmp(value.string, text, size));
}
}


/* EN/RU: See xml_names.hpp. / См. xml_names.hpp. */
FVM_Value empty_xml_uri()
{
    FVM_Value uri;
    fvm_value_string(&uri, "");
    return uri;
}


/* EN/RU: See xml_names.hpp. / См. xml_names.hpp. */
XmlName resolve_xml_name(const XmlName &name, const FVM_Value &default_uri)
{
    XmlName resolved = name;
    if (resolved.uri.type == FVM_VALUE_UNDEFINED)
    {
        if (core_name(resolved.local, "*"))
        {
            resolved.uri = fvm_xml::object(0);
        }
        else
        {
            resolved.uri = resolved.attribute ? empty_xml_uri() : default_uri;
        }
    }
    return resolved;
}


/* [GC:] EN/RU: See xml_names.hpp. / См. xml_names.hpp. */
bool xml_qname(FVM_Context *context, const FVM_Value &value, XmlName &out)
{
    if (library_value_id(context, value) != NativeQName)
    {
        return false;
    }
    out.local = load_slot(value.object, LibrarySecond);
    out.uri = load_slot(value.object, LibraryFirst);
    const FVM_Value flag = load_slot(value.object, LibraryThird);
    out.attribute = flag.type == FVM_VALUE_BOOLEAN && flag.boolean;
    out.indexed = false;
    out.alternates = 0;
    out.protected_namespace = load_object(value.object, LibraryFourth);
    return true;
}


/* EN/RU: See xml_names.hpp. / См. xml_names.hpp. */
bool xml_local_name(const FVM_Value &name)
{
    const size_t size = fvm_value_string_size(&name);
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned char value = static_cast<unsigned char>(name.string[i]);
        if (!(value >= 0x80 || value == '_' || (value >= 'a' && value <= 'z') ||
              (value >= 'A' && value <= 'Z') || (i && (value == '-' || value == '.' ||
              (value >= '0' && value <= '9')))))
        {
            return false;
        }
    }
    return size != 0;
}


/* EN/RU: See xml_names.hpp. / См. xml_names.hpp. */
bool xml_namespace_declaration(const char *text, size_t size)
{
    const size_t width = sizeof(Xmlns) - 1;
    return size >= width && !std::memcmp(text, Xmlns, width) &&
        (size == width || text[width] == ':');
}


/* [GC:] EN/RU: See xml_names.hpp. / См. xml_names.hpp. */
FVM_Result xml_namespace_uri(FVM_Object &node, const char *text, size_t prefix, bool attribute,
                             FVM_ExecutionWorkScope &work, FVM_Value &uri, bool *declared, bool visible_only)
{
    uri = empty_xml_uri();
    if (declared)
    {
        *declared = false;
    }
    if (!prefix && attribute)
    {
        return FVM_OK;
    }
    if (prefix == 3 && !std::memcmp(text, "xml", prefix))
    {
        if (declared)
        {
            *declared = true;
        }
        return fvm_value_string(&uri, XmlUri);
    }
    if (prefix > FVM_XML_MAX_BYTES)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t width = sizeof(Prefix) - 1;
    fvm_detail::vector<char> spelling;
    if (prefix)
    {
        spelling.resize(width + prefix);
        std::memcpy(spelling.begin(), Prefix, width);
        std::memcpy(spelling.begin() + width, text, prefix);
    }
    const fvm_detail::string key(prefix ? spelling.begin() : Xmlns, prefix ? spelling.size() : sizeof(Xmlns) - 1);
    FVM_Object *current = &node;
    for (unsigned int depth = 0; current && depth <= FVM_XML_MAX_DEPTH; ++depth)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (const FVM_Object *attrs = fvm_xml::edge(current, "attributes"))
        {
            const fvm_xml::Properties::const_iterator found = attrs->properties.find(key);
            if (found != attrs->properties.end() && (!visible_only || !fvm_xml::name_binding(*attrs, key)))
            {
                if (declared)
                {
                    *declared = true;
                }
                uri = found->second;
                return FVM_OK;
            }
        }
        current = fvm_xml::edge(fvm_xml::state(node.owner, current), "parent");
    }
    if (prefix)
    {
        uri = fvm_xml::object(0);
    }
    return FVM_OK;
}


/* EN/RU: See xml_names.hpp. / См. xml_names.hpp. */
FVM_Result match_xml_name(FVM_Object &node, const char *text, size_t size, const XmlName &name,
                          FVM_ExecutionWorkScope &work, bool &matches)
{
    const char *sep = static_cast<const char *>(std::memchr(text, ':', size));
    const size_t prefix = sep ? static_cast<size_t>(sep - text) : 0;
    const size_t start = sep ? prefix + 1 : 0;
    matches = core_name(name.local, "*") || equals(name.local, text + start, size - start);
    if (!matches || name.uri.type == FVM_VALUE_NULL)
    {
        return FVM_OK;
    }
    FVM_Value actual;
    const FVM_Result result = xml_namespace_uri(node, text, prefix, name.attribute, work, actual);
    matches = result == FVM_OK && equals(actual, name.uri.string, fvm_value_string_size(&name.uri));
    if (result == FVM_OK && !matches && name.alternates)
    {
        const fvm_xml::Slots &uris = name.alternates->indexed;
        for (fvm_xml::Slots::const_iterator i = uris.begin(); i != uris.end(); ++i)
        {
            const FVM_Result budget = work.step();
            if (budget != FVM_OK)
            {
                return budget;
            }
            if (equals(actual, i->second.string, fvm_value_string_size(&i->second)))
            {
                matches = true;
                break;
            }
        }
    }
    return result;
}
}
