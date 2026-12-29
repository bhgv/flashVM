/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share exact numeric Array and Vector slots across the interpreter and both JITs.
 * RU: Общий доступ к числовым элементам Array и Vector в интерпретаторе и обоих JIT.
 */
#include "numeric_index.hpp"
#include "array_instance.hpp"
#include "vector_value.hpp"
#include "../core/numeric_words.hpp"
#include "../standard/base_state.hpp"
#include <cstring>

namespace fvm_avm2
{


/* EN: Match the native descriptor name without allocating a temporary string.
 * RU: Сравнить имя штатного дескриптора без создания временной строки. */
static bool length_name(const fvm_detail::string &name)
{
    return name.size() == sizeof("length") - 1 && !std::memcmp(name.data(), "length", name.size());
}


/* [GC:] EN/RU: See numeric_index.hpp. / См. numeric_index.hpp. */
bool numeric_sequence(FVM_Context *context, const FVM_Value &receiver)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.metatable ||
        receiver.object->owner != context || receiver.object->metatable)
    {
        return false;
    }
    const FVM_Object &owner = *receiver.object;
    if (owner.resource_kind == FVM_RESOURCE_AVM2_VECTOR)
    {
        const VectorValue *vector = static_cast<const VectorValue *>(owner.resource);
        return vector && (vector->type == VectorNumberType || vector->type == VectorIntType ||
                          vector->type == VectorUIntType);
    }
    /* EN: Only the standard length descriptor may carry flags. Other descriptors,
     * subclasses and watchers stay on the normal property path.
     * RU: Флаги разрешены только у штатного length. Прочие дескрипторы, подклассы
     * и наблюдатели обслуживаются обычным путём свойств. */
    return owner.resource_kind == FVM_RESOURCE_ARRAY && !array_instance_fields(&owner) &&
        owner.watchers.empty() && owner.properties.empty() && owner.attributes.size() == 1 &&
        length_name(owner.attributes.begin()->first) && owner.accessors.size() == 1 &&
        length_name(owner.accessors.begin()->first) && fvm_base_array_length_accessor(owner.accessors.begin()->second) &&
        owner.resource_result_valid && owner.resource_result.type == FVM_VALUE_NUMBER &&
        !owner.resource_result.metatable && owner.resource_result.number >= 0 &&
        owner.resource_result.number <= FVM_INT32_MAX_LONG &&
        owner.resource_result.number == static_cast<long>(owner.resource_result.number);
}


namespace
{


/* [GC:] EN: A hole, noncanonical key or nonnumeric slot needs ordinary dispatch.
 * RU: Пропуск, неканонический ключ или нечисловой слот требуют обычной диспетчеризации. */
double *element(FVM_Object &owner, double key)
{
    if (!(key >= 0 && key < FVM_UINT32_MASK) || key != static_cast<unsigned long>(key))
    {
        return 0;
    }
    const unsigned long index = static_cast<unsigned long>(key);
    FVM_Value *slot;
    if (owner.resource_kind == FVM_RESOURCE_ARRAY)
    {
        if (key >= owner.resource_result.number)
        {
            return 0;
        }
        const fvm_detail::map<unsigned long, FVM_Value>::iterator entry = owner.indexed.find(index);
        if (entry == owner.indexed.end())
        {
            return 0;
        }
        slot = &entry->second;
    }
    else
    {
        VectorValue &vector = *static_cast<VectorValue *>(owner.resource);
        if (index >= vector.elements.size())
        {
            return 0;
        }
        slot = &vector.elements[index];
    }
    return slot->type == FVM_VALUE_NUMBER && !slot->metatable ? &slot->number : 0;
}
}


/* [GC:] EN/RU: See numeric_index.hpp. / См. numeric_index.hpp. */
const double *sequence_read(FVM_Object *owner, double key)
{
    return element(*owner, key);
}


/* [GC:] EN/RU: See numeric_index.hpp. / См. numeric_index.hpp. */
const double *sequence_write(FVM_Object *owner, double key, double value)
{
    double *slot = element(*owner, key);
    if (!slot)
    {
        return 0;
    }
    if (owner->resource_kind == FVM_RESOURCE_AVM2_VECTOR)
    {
        const Type type = static_cast<VectorValue *>(owner->resource)->type;
        if (type == VectorIntType || type == VectorUIntType)
        {
            const unsigned long bits = fvm_numeric_word(value);
            value = type == VectorIntType ? fvm_numeric_signed_word(bits) : static_cast<double>(bits);
        }
    }
    *slot = value;
    return slot;
}
}
