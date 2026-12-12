/* Copyright (c) 2026 bhgv
 * [GC:] EN: Update unqualified E4X attributes on an XML element.
 * RU: Изменять неквалифицированные атрибуты E4X элемента XML.
 */
#include "xml_value.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/xml/xml_internal.hpp"
#include <cstring>

#define FVM_AVM2_XML_AMBIGUOUS_TARGET 1089U /* Assignment expects one item. / Запись ожидает один элемент. */

namespace fvm_avm2
{
namespace
{


/* EN: Match an admitted XML name byte, allowing UTF-8 bytes from managed strings.
 * RU: Проверить байт допустимого имени XML, включая байты UTF-8 управляемой строки. */
bool name_character(unsigned char value, bool first)
{
    return value >= 0x80 || value == '_' || (value >= 'a' && value <= 'z') ||
        (value >= 'A' && value <= 'Z') || (!first && (value == '-' || value == '.' ||
        (value >= '0' && value <= '9')));
}


/* EN: Recognize simple non-namespace attribute names.
 * RU: Распознать простое имя атрибута без пространства имён. */
bool simple(const FVM_Value &name)
{
    if (name.type != FVM_VALUE_STRING || core_name(name, "xmlns"))
    {
        return false;
    }
    const size_t size = fvm_value_string_size(&name);
    for (size_t i = 0; i < size; ++i)
    {
        if (!name_character(static_cast<unsigned char>(name.string[i]), i == 0))
        {
            return false;
        }
    }
    return size != 0;
}


/* EN: Exclude namespace declarations from an attribute wildcard.
 * RU: Исключить объявления пространств из подстановочного запроса атрибутов. */
bool declaration(const fvm_detail::string &name)
{
    return name == "xmlns" || (name.size() > 6 && !std::memcmp(name.c_str(), "xmlns:", 6));
}
}


/* [GC:] EN/RU: See xml_value.hpp. / См. xml_value.hpp. */
FVM_Result XmlOperation::update_attribute(FVM_Object &value, const FVM_Value &name,
                                           const FVM_Value *assigned, FVM_Value &out)
{
    const bool all = !assigned && core_name(name, "*");
    if (!all && !simple(name))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Context *context = value.owner;
    FVM_Object *item = &value;
    if (value.resource_kind == FVM_RESOURCE_AVM2_XML_LIST)
    {
        if (value.indexed.size() != 1)
        {
            return raise_error(context, NativeTypeError, "XML attribute update requires one target",
                               FVM_AVM2_XML_AMBIGUOUS_TARGET);
        }
        item = value.indexed.begin()->second.object;
    }
    FVM_Object *node = xml_node(*item);
    FVM_ObjectRootScope retained(context, node);
    FVM_Object *data = fvm_xml::state(context, node);
    if (!assigned)
    {
        fvm_value_boolean(&out, 1);
    }
    if (!data || fvm_xml::kind(data) != FVM_XML_ELEMENT)
    {
        return FVM_OK;
    }
    FVM_Object *attribute_store = fvm_xml::edge(node, "attributes");
    if (assigned)
    {
        FVM_Value text = *assigned;
        const FVM_Result result = frame_.coerce_operand(text, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_xml::Properties &attributes = attribute_store->properties;
        const fvm_detail::string key(name.string, fvm_value_string_size(&name));
        if (fvm_value_string_size(&text) > FVM_XML_MAX_BYTES ||
            (attributes.size() >= FVM_XML_MAX_NODES && attributes.find(key) == attributes.end()))
        {
            return FVM_OUT_OF_MEMORY;
        }
        attributes[key] = text;
        return FVM_OK;
    }
    fvm_xml::Properties &attributes = attribute_store->properties;
    if (!all)
    {
        attributes.erase(fvm_detail::string(name.string, fvm_value_string_size(&name)));
        return FVM_OK;
    }
    fvm_xml::Properties kept;
    for (fvm_xml::Properties::const_iterator i = attributes.begin(); i != attributes.end(); ++i)
    {
        const FVM_Result result = frame_.script_.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (declaration(i->first))
        {
            kept[i->first] = i->second;
        }
    }
    attributes.swap(kept);
    return FVM_OK;
}
}
