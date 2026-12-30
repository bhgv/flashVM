/* Copyright (c) 2026 bhgv
 * EN: Check AVM2 `in` membership using the receiver's native key semantics.
 * RU: Проверить `in` в AVM2 с учётом правил ключей получателя.
 */
#include "activation.hpp"
#include "host_bindings.hpp"
#include "library_dictionary.hpp"
#include "native_library.hpp"
#include "native_prototypes.hpp"
#include "proxy.hpp"
#include "xml_value.hpp"
#include "../avm1/member_key.hpp"
#include "../core/value_compare.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Inspect native Table indices and their metatables without reading a live slot.
 * RU: Проверить индексы Table и метатаблиц без чтения значения живой ячейки. */
bool indexed_table_member(const FVM_Object *table, unsigned long index)
{
    for (unsigned int depth = 0; table && depth < FVM_PROTOTYPE_MAX_DEPTH; ++depth)
    {
        if (table->indexed.find(index) != table->indexed.end())
        {
            return true;
        }
        table = table->metatable;
    }
    return false;
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::contains_property()
{
    const size_t first = stack_.size() - 2;
    const FVM_Value &receiver = stack_.back();
    FVM_Context *context = script_.context;
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != context)
    {
        return raise_error(context, NativeTypeError, "Invalid right operand of in", FVM_AVM2_NULL_PROPERTY_ERROR);
    }
    FVM_Value name = stack_[first];
    int present = 0;
    FVM_Result result = FVM_OK;
    if (dictionary_value(context, receiver))
    {
        FVM_Value ignored;
        bool found = false;
        result = dictionary_read(*receiver.object, name, ignored, found);
        present = found ? 1 : 0;
    }
    else if (xml_value(context, receiver))
    {
        XmlName selector;
        result = XmlOperation(*this).selection_name(name, false, selector, true);
        if (result == FVM_OK)
        {
            unsigned long index;
            if (selector.indexed && !selector.attribute && xml_index(selector.local, index))
            {
                present = receiver.object->resource_kind == FVM_RESOURCE_AVM2_XML ?
                    index == 0 : index < receiver.object->indexed.size();
            }
            else
            {
                result = xml_has_name(*receiver.object, selector, script_.work, present);
                XmlName qualified;
                if (result == FVM_OK && !present && !selector.attribute &&
                    (!xml_qname(context, name, qualified) || fvm_values_strict_equal(qualified.uri, empty_xml_uri())))
                {
                    result = xml_prototype_has(script_, receiver, selector.local, present);
                }
            }
        }
    }
    else if (proxy_receiver(script_.movie, receiver))
    {
        result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (result == FVM_OK)
        {
            result = has_public_member(receiver, name, present);
        }
        if (result == FVM_OK && !present)
        {
            FVM_Value found;
            result = ProxyOperation(*this).call(receiver, ProxyHas, name, 0, 0, found);
            present = result == FVM_OK && found.boolean;
        }
    }
    else if (extension_table_instance(context, receiver.object) && fvm_avm1_raw_table_key(context, receiver, name))
    {
        present = indexed_table_member(receiver.object, static_cast<unsigned long>(name.number));
    }
    else
    {
        result = coerce(context, name, StringType, true);
        if (result == FVM_OK)
        {
            result = has_public_member(receiver, name, present);
        }
    }
    if (result == FVM_OK)
    {
        stack_.pop_back();
        FVM_Value contained;
        fvm_value_boolean(&contained, present != 0);
        stack_.set_back(contained);
    }
    return result;
}
}
