/* Copyright (c) 2026 bhgv
 * [GC:] EN: Advance activation-local AVM2 enumeration cursors over rooted public keys.
 * RU: Продвигать курсоры AVM2 в активации по удерживаемым публичным ключам.
 */
#include "proxy.hpp"
#include "activation.hpp"
#include "vector_value.hpp"
#include "array_instance.hpp"
#include "library_dictionary.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "xml_value.hpp"
#include "../capi/property_enumerate_constants.h"
#include "../core/property_key.hpp"
#include "../core/numeric_constants.h"
#include "../standard/movieclip_storage.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/property.h"
#include "flashvm/table.h"
#include <cmath>

FVM_Result fvm_avm2_enumerate_own(FVM_Context *, FVM_Object *, bool, FVM_ExecutionWorkScope &, FVM_Object **);

namespace fvm_avm2
{
namespace
{
const size_t cursor_width = FVM_PROPERTY_ENUMERATE_MAX_NAMES + 1U; /* Index zero starts or ends a loop. */
const size_t cursor_limit = 64U; /* Simultaneous enumeration sites in one activation. */
const size_t cursor_roots = 2U; /* Current receiver and own key snapshot per slot. */


/* EN: Read a checked nonnegative AVM2 cursor without invoking user coercions.
 * RU: Прочитать проверенный неотрицательный курсор без пользовательских преобразований. */
size_t cursor_index(const FVM_Value &value)
{
    return value.type == FVM_VALUE_NUMBER && value.number >= 0 &&
        value.number < cursor_limit * cursor_width && value.number == std::floor(value.number) ?
        static_cast<size_t>(value.number) : cursor_limit * cursor_width;
}


/* [GC:] EN: Determine if a snapshotted own key still exists, without invoking a getter.
 * Live views use the key snapshot and resolve their current values when read.
 * RU: Проверить, осталось ли собственное имя из снимка, без вызова геттера.
 * Живое представление использует снимок имён, а значения получает при чтении. */
FVM_Result still_enumerable(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, int &present)
{
    present = 1;
    FVM_Object *object = receiver.object;
    if (object->resource_kind == FVM_RESOURCE_STYXRPC_CELL_VIEW)
    {
        return FVM_OK;
    }
    const FVM_AVM2Movie *domain = instance_domain(context, receiver);
    const Instance target = domain ? instance(*domain, receiver) : Instance();
    const fvm_detail::string key(name.string, fvm_value_string_size(&name));
    const bool authored_map = target.storage && !array_instance_fields(object);
    FVM_Object *storage = authored_map ? target.storage : object;
    const fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator attributes = storage->attributes.find(key);
    if (attributes != storage->attributes.end() && (attributes->second & FVM_PROPERTY_DONT_ENUM))
    {
        present = 0;
        return FVM_OK;
    }
    if (authored_map || shader_dynamic(library_value_id(context, receiver)))
    {
        present = storage->properties.find(key) != storage->properties.end();
        return FVM_OK;
    }
    unsigned long index;
    if (object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT && fvm_property_terminated(key) &&
        fvm_as_index(key.c_str(), &index) && object->indexed.find(index) != object->indexed.end())
    {
        return FVM_OK;
    }
    return fvm_object_has_own_bytes(context, object, name.string, key.size(), &present);
}


/* EN: Read the fixed XML name field selected by cursor. QName names and values
 * have distinct orders in AVM2, while Namespace uses URI before prefix in both.
 * RU: Прочитать фиксированное поле XML-имени по cursor. У QName порядок
 * имён и значений различается, у Namespace URI всегда предшествует префиксу. */
FVM_Result xml_name_entry(const FVM_Object &receiver, GlobalNative id, size_t cursor, Opcode opcode, FVM_Value &out)
{
    const bool first = cursor == 1;
    const bool qualified = id == NativeQName;
    if (opcode == NextName)
    {
        return fvm_value_string(&out, first ? "uri" : qualified ? "localName" : "prefix");
    }
    out = load_slot(&receiver, first != qualified ? LibraryFirst : LibrarySecond);
    return FVM_OK;
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
void Activation::retire_enumeration(size_t slot)
{
    enumerations_[slot].length = 0;
    FVM_Value empty;
    fvm_value_undefined(&empty);
    enumeration_roots_.set(cursor_roots * slot, empty);
    enumeration_roots_.set(cursor_roots * slot + 1, empty);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::snapshot_keys(size_t slot, const FVM_Value &receiver)
{
    retire_enumeration(slot);
    enumeration_roots_.set(cursor_roots * slot, receiver);
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != script_.context)
    {
        return FVM_OK;
    }
    const FVM_AVM2Movie *domain = instance_domain(script_.context, receiver);
    const Instance target = domain ? instance(*domain, receiver) : Instance();
    const bool authored_map = target.storage && !array_instance_fields(receiver.object);
    FVM_Object *source = authored_map ? target.storage : receiver.object;
    const bool shader_map = shader_dynamic(library_value_id(script_.context, receiver));
    if (authored_map ? domain->classes[target.index].sealed : !shader_map && !native_data_object(script_.context, source))
    {
        return FVM_OK;
    }
    FVM_Object *keys = 0;
    const FVM_Result status = fvm_avm2_enumerate_own(script_.context, source, authored_map || shader_map, script_.work, &keys);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!keys || keys->indexed.size() >= cursor_width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    enumerations_[slot].length = keys->indexed.size();
    enumeration_roots_.set(cursor_roots * slot + 1, fvm_movieclip_storage::object(keys));
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::advance_enumeration(const Instruction &ins, FVM_Value &receiver, size_t &cursor)
{
    size_t slot = cursor / cursor_width;
    size_t offset = cursor % cursor_width;
    FVM_Result result = FVM_OK;
    const bool chain = ins.opcode == HasNext2;
    if (!cursor)
    {
        size_t free_slot = enumerations_.size();
        for (slot = 0; slot < enumerations_.size(); ++slot)
        {
            const Instruction *prior = enumerations_[slot].site;
            if (prior == &ins || (chain && prior && prior->opcode == HasNext2 &&
                prior->index == ins.index && prior->arguments == ins.arguments))
            {
                break;
            }
            if (free_slot == enumerations_.size() && enumeration_roots_[slot * cursor_roots].type == FVM_VALUE_UNDEFINED)
            {
                free_slot = slot;
            }
        }
        if (slot == enumerations_.size())
        {
            slot = free_slot;
            if (slot == enumerations_.size())
            {
                if (slot >= cursor_limit || slot >= available_ / (sizeof(Enumeration) + cursor_roots * sizeof(FVM_Value)))
                {
                    return FVM_OUT_OF_MEMORY;
                }
                const Enumeration empty = {0, 0, 0};
                enumeration_roots_.resize((slot + 1) * cursor_roots);
                enumerations_.push_back(empty);
            }
        }
        enumerations_[slot].site = &ins;
        enumerations_[slot].depth = 0;
        result = snapshot_keys(slot, receiver);
    }
    else if (!offset || slot >= enumerations_.size() || receiver.type != FVM_VALUE_OBJECT ||
        enumeration_roots_[cursor_roots * slot].type != FVM_VALUE_OBJECT ||
        enumeration_roots_[cursor_roots * slot].object != receiver.object)
    {
        slot = enumerations_.size();
    }
    while (result == FVM_OK && slot < enumerations_.size())
    {
        const Enumeration &state = enumerations_[slot];
        while (result == FVM_OK && offset < state.length)
        {
            FVM_Value key;
            result = script_.work.step();
            if (result == FVM_OK)
            {
                FVM_Object *keys = enumeration_roots_[cursor_roots * slot + 1].object;
                result = fvm_table_get_index(script_.context, keys, static_cast<unsigned long>(offset++), &key);
            }
            int present = 0;
            if (result == FVM_OK && key.type == FVM_VALUE_STRING)
            {
                result = still_enumerable(script_.context, receiver, key, present);
            }
            if (result == FVM_OK && present)
            {
                cursor = slot * cursor_width + offset;
                return FVM_OK;
            }
        }
        if (result != FVM_OK)
        {
            break;
        }
        FVM_Object *next = chain && receiver.type == FVM_VALUE_OBJECT && receiver.object ?
            receiver.object->prototype : 0;
        if (!next)
        {
            break;
        }
        if (++enumerations_[slot].depth >= FVM_PROTOTYPE_MAX_DEPTH)
        {
            result = FVM_ERROR;
            break;
        }
        receiver = fvm_movieclip_storage::object(next);
        offset = 0;
        result = script_.work.step();
        if (result == FVM_OK)
        {
            result = snapshot_keys(slot, receiver);
        }
    }
    if (slot < enumerations_.size())
    {
        retire_enumeration(slot);
    }
    cursor = 0;
    if (chain)
    {
        default_value(ObjectType, receiver);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::enumerate(const Instruction &ins)
{
    const bool local = ins.opcode == HasNext2;
    const size_t first = local ? 0 : stack_.size() - 2;
    FVM_Value receiver = local ? locals_[ins.index] : stack_[first];
    FVM_Value index = local ? locals_[ins.arguments] : stack_.back();
    size_t cursor = cursor_index(index);
    FVM_Value value;
    fvm_value_undefined(&value);
    FVM_Result result = FVM_OK;
    const GlobalNative name_kind = library_value_id(script_.context, receiver);
    const VectorValue *vector = vector_value(script_.context, receiver);
    const bool name_fields = name_kind == NativeQName || name_kind == NativeNamespace;
    if (proxy_receiver(script_.movie, receiver))
    {
        const bool next = local || ins.opcode == HasNext;
        const ProxyHook hook = next ? ProxyNextIndex : ins.opcode == NextName ? ProxyNextName : ProxyNextValue;
        result = ProxyOperation(*this).call(receiver, hook, index, 0, 0, value);
        if (result == FVM_OK && next && local)
        {
            store_local(ins.arguments, value);
            if (!value.number)
            {
                default_value(ObjectType, receiver);
                store_local(ins.index, receiver);
            }
            fvm_value_boolean(&value, value.number != 0);
        }
    }
    else if (dictionary_value(script_.context, receiver))
    {
        if (local || ins.opcode == HasNext)
        {
            result = script_.work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            cursor = dictionary_next(*receiver.object, cursor);
            if (local)
            {
                if (!cursor)
                {
                    default_value(ObjectType, receiver);
                    store_local(ins.index, receiver);
                }
                fvm_value_number(&index, static_cast<double>(cursor));
                store_local(ins.arguments, index);
                fvm_value_boolean(&value, cursor != 0);
            }
            else
            {
                fvm_value_number(&value, static_cast<double>(cursor));
            }
        }
        else
        {
            value = dictionary_element(*receiver.object, cursor, ins.opcode == NextValue);
        }
    }
    else if (vector || name_fields || xml_value(script_.context, receiver))
    {
        const size_t count = vector ? vector->elements.size() : name_fields ? LibrarySecond - LibraryFirst + 1U :
            receiver.object->resource_kind == FVM_RESOURCE_AVM2_XML ?
            1 : receiver.object->indexed.size();
        if (vector)
        {
            /* EN: A live dense cursor needs no slot bits. Reject stale and fractional cursors.
             * RU: Живому плотному курсору не нужны биты слота. Отбросить устаревшие и дробные значения. */
            cursor = index.type == FVM_VALUE_NUMBER && index.number >= 0 &&
                index.number <= count && index.number == std::floor(index.number) ?
                static_cast<size_t>(index.number) : count + 1;
        }
        if (local || ins.opcode == HasNext)
        {
            result = script_.work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            cursor = cursor < count ? cursor + 1 : 0;
            if (local)
            {
                if (!cursor)
                {
                    default_value(ObjectType, receiver);
                    store_local(ins.index, receiver);
                }
                fvm_value_number(&index, static_cast<double>(cursor));
                store_local(ins.arguments, index);
                fvm_value_boolean(&value, cursor != 0);
            }
            else
            {
                fvm_value_number(&value, static_cast<double>(cursor));
            }
        }
        else if (cursor && cursor <= count)
        {
            if (vector && ins.opcode == NextValue)
            {
                value = vector->elements[cursor - 1];
            }
            else if (name_fields)
            {
                result = xml_name_entry(*receiver.object, name_kind, cursor, ins.opcode, value);
            }
            else
            {
                fvm_value_number(&value, static_cast<double>(cursor - 1));
                if (ins.opcode == NextValue)
                {
                    const FVM_Value key = value;
                    XmlName selected;
                    selected.local = key;
                    selected.uri = empty_xml_uri();
                    selected.indexed = true;
                    result = xml_select(*receiver.object, selected, false, script_.work, value);
                }
            }
        }
    }
    else if (local || ins.opcode == HasNext)
    {
        result = advance_enumeration(ins, receiver, cursor);
        if (local)
        {
            store_local(ins.index, receiver);
            fvm_value_number(&index, static_cast<double>(cursor));
            store_local(ins.arguments, index);
            fvm_value_boolean(&value, cursor != 0);
        }
        else
        {
            fvm_value_number(&value, static_cast<double>(cursor));
        }
    }
    else
    {
        const size_t slot = cursor / cursor_width;
        const size_t offset = cursor % cursor_width;
        if (offset && slot < enumerations_.size() && offset <= enumerations_[slot].length &&
            receiver.type == FVM_VALUE_OBJECT && enumeration_roots_[slot * cursor_roots].type == FVM_VALUE_OBJECT &&
            enumeration_roots_[slot * cursor_roots].object == receiver.object)
        {
            FVM_Value key;
            result = fvm_table_get_index(script_.context, enumeration_roots_[slot * cursor_roots + 1].object,
                static_cast<unsigned long>(offset - 1), &key);
            if (result == FVM_OK && key.type == FVM_VALUE_STRING)
            {
                if (ins.opcode == NextName)
                {
                    value = key;
                }
                else
                {
                    unsigned long numeric;
                    const fvm_detail::string name(key.string, fvm_value_string_size(&key));
                    const bool indexed = receiver.object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT &&
                        fvm_property_terminated(name) && fvm_as_index(name.c_str(), &numeric) &&
                        receiver.object->indexed.find(numeric) != receiver.object->indexed.end();
                    result = indexed ? fvm_table_get_index(script_.context, receiver.object, numeric, &value) :
                        access_late(receiver, key, 0, value);
                }
            }
        }
    }
    if (result == FVM_OK)
    {
        if (!local)
        {
            stack_.resize(first);
        }
        stack_.push_back(value);
    }
    return result;
}
}
