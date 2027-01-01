/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read and edit native sparse Array and dense Vector storage from
 * a scoped FRE callback without invoking guest property getters/setters.
 * RU: Читать и изменять разреженный Array и плотный Vector из обработчика
 * FRE без вызова скриптовых геттеров и сеттеров.
 */
#include "fre_collections.hpp"
#include "../avm2/byte_array.hpp"
#include "../core/runtime.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/property_lookup.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/property.h"
#include <cmath>
#include <cstdio>

namespace fvm_fre
{


/* [GC:] EN/RU: Contract in fre_frame.hpp. / Договор в fre_frame.hpp. */
FREObjectType collection_type(FVM_Context *owner, const FVM_Value &value)
{
    if (!owner || value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != owner)
    {
        return FRE_TYPE_OBJECT;
    }
    const FVM_Object &object = *value.object;
    if (object.resource_kind == FVM_RESOURCE_ARRAY && !object.resource)
    {
        return FRE_TYPE_ARRAY;
    }
    return fvm_avm2::vector_value(owner, value) ? FRE_TYPE_VECTOR : FRE_TYPE_OBJECT;
}
}


namespace fvm_fre_collections
{
using fvm_fre::Frame;
using fvm_avm2::VectorValue;
typedef FVM_GCPropertyValues<unsigned long> Slots; /* Sparse own values / Разреженные свои значения. */


/* EN: Map native resource errors without creating an AS exception.
 * RU: Преобразовать ошибки ресурса без создания исключения AS. */
FREResult result(FVM_Result status)
{
    if (status == FVM_OK)
    {
        return FRE_OK;
    }
    return status == FVM_OUT_OF_MEMORY ? FRE_INSUFFICIENT_MEMORY : FRE_ILLEGAL_STATE;
}


/* [GC:] EN: Resolve one live collection with a valid native length.
 * Output pointers are borrowed until callback exit; no other thread may use them.
 * RU: Найти живую коллекцию с корректной нативной длиной. Указатели
 * заимствуются на время обработчика и недоступны другим потокам. */
FREResult resolve(FREObject token, FVM_Object *&array, VectorValue *&vector, uint32_t &length)
{
    Frame *frame = fvm_fre::current;
    if (!frame)
    {
        return FRE_WRONG_THREAD;
    }
    if (frame->acquired)
    {
        return FRE_ILLEGAL_STATE;
    }
    const FVM_Value *entry = frame->find(token);
    if (!entry)
    {
        return FRE_INVALID_OBJECT;
    }
    const FREObjectType type = fvm_fre::collection_type(frame->owner, *entry);
    if (type == FRE_TYPE_VECTOR)
    {
        vector = fvm_avm2::vector_value(frame->owner, *entry);
        if (vector->elements.size() > 0xffffffffU)
        {
            return FRE_ILLEGAL_STATE;
        }
        length = static_cast<uint32_t>(vector->elements.size());
    }
    else if (type == FRE_TYPE_ARRAY)
    {
        array = entry->object;
        const FVM_Value &size = array->resource_result;
        const FVM_AccessorEntry *access = array->accessors.get_entry("length") ?
            &array->accessors.get_entry("length")->second : 0;
        if (!access || !fvm_base_array_length_accessor(*access) ||
            !array->resource_result_valid || size.type != FVM_VALUE_NUMBER ||
            !(size.number >= 0 && size.number <= 4294967295.0 && size.number == std::floor(size.number)))
        {
            return FRE_ILLEGAL_STATE;
        }
        length = static_cast<uint32_t>(size.number);
    }
    else
    {
        return FRE_TYPE_MISMATCH;
    }
    return FRE_OK;
}


/* EN: Refuse alternate indexed descriptors rather than bypass their behavior.
 * Reading ordinary data is allowed despite its readonly flag.
 * RU: Отклонить альтернативные дескрипторы индекса, не обходя их поведение.
 * Чтение обычных данных разрешено и при признаке readonly. */
FREResult index_policy(FVM_Object &array, const char *name, bool write)
{
    if (array.accessors.get_entry(name) || array.properties.get(name) || array.watchers.get_entry(name))
    {
        return FRE_ILLEGAL_STATE;
    }
    const unsigned int flags = array.attributes.get_entry(name) ? array.attributes.get_entry(name)->second : 0;
    return write && (flags & FVM_PROPERTY_READ_ONLY) ? FRE_READ_ONLY : FRE_OK;
}


/* EN: Missing and undefined cells have a unique invalid token, not AS null.
 * Do not put that token in the table or reuse it during another invocation.
 * RU: Пропуск и undefined имеют уникальный недействительный токен, не null AS.
 * Не заносить его в таблицу и не использовать повторно. */
FREResult missing(FREObject *out)
{
    const uintptr_t token = fvm_fre_next_token();
    if (!token)
    {
        return FRE_ILLEGAL_STATE;
    }
    *out = reinterpret_cast<FREObject>(token);
    return FRE_OK;
}


/* EN: Check a typed Vector assignment without scripted conversion. Only exact
 * representable values are admitted; reference specializations accept null.
 * RU: Проверить присваивание Vector без скриптового преобразования. Разрешены
 * точные представимые значения, для ссылочных специализаций — также null. */
bool matches(FVM_Context *owner, fvm_avm2::Type type, const FVM_Value &value)
{
    using namespace fvm_avm2;
    const Type element = vector_element_type(type);
    switch (element)
    {
    case AnyType:
    case ObjectType:
        return true;
    case IntType:
        return value.type == FVM_VALUE_NUMBER && value.number >= -2147483648.0 &&
            value.number <= 2147483647.0 && value.number == std::floor(value.number);
    case UIntType:
        return value.type == FVM_VALUE_NUMBER && value.number >= 0 &&
            value.number <= 4294967295.0 && value.number == std::floor(value.number);
    case NumberType:
        return value.type == FVM_VALUE_NUMBER;
    case StringType:
        return value.type == FVM_VALUE_STRING || value.type == FVM_VALUE_NULL;
    default:
        if (value.type == FVM_VALUE_NULL)
        {
            return vector_reference_elements(type);
        }
        if (type == VectorSpatialType)
        {
            return value.type == FVM_VALUE_OBJECT && value.object &&
                value.object->resource_kind == FVM_RESOURCE_AVM2_VECTOR3D && fvm_fre::spatial_argument(owner,value);
        }
        if (element == BitmapDataType)
        {
            return fvm_fre::bitmap_argument(owner, value);
        }
        if (vector_instance_type(element))
        {
            const VectorValue *nested = vector_value(owner, value);
            return nested && nested->type == element;
        }
        return false;
    }
}


/* EN/RU: See fre_collections.hpp. / См. fre_collections.hpp. */
FREResult vector_length(const FVM_Value &value, uint32_t &length)
{
    if (value.metatable || value.type != FVM_VALUE_NUMBER)
    {
        return FRE_TYPE_MISMATCH;
    }
    if (!(value.number >= 0 && value.number <= 4294967295.0 && std::floor(value.number) == value.number))
    {
        return FRE_INVALID_ARGUMENT;
    }
    length = static_cast<uint32_t>(value.number);
    return FRE_OK;
}


/* [GC:] EN: Resize dense storage using the existing VM byte allocation limit
 * and the remaining per-call budget. Initialize new cells before return.
 * RU: Изменить размер плотного хранилища под лимитом памяти VM и остатком
 * бюджета вызова. Перед возвратом инициализировать новые ячейки. */
FREResult resize_vector(Frame &frame, VectorValue &vector, uint32_t length, size_t reserved)
{
    if (vector.fixed)
    {
        return FRE_READ_ONLY;
    }
    const size_t prior = vector.elements.size();
    const size_t limit = fvm_avm2::byte_array_limit(frame.owner) / sizeof(FVM_Value);
    const size_t changed = length > vector.elements.capacity() ? length :
        (length > prior ? length - prior : prior - length);
    if (length > limit || reserved > frame.available ||
        changed > (frame.available - reserved) / sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (fvm_avm2::charge_byte_array(work, changed * sizeof(FVM_Value)) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (length > vector.elements.capacity())
    {
        vector.elements.reserve(length);
    }
    vector.elements.resize(length);
    FVM_Value initial;
    fvm_value_undefined(&initial);
    if (fvm_avm2::vector_reference_elements(vector.type))
    {
        initial.type = FVM_VALUE_NULL;
    }
    else
    {
        fvm_value_number(&initial, 0);
    }
    for (size_t i = prior; i < length; ++i)
    {
        vector.elements.set(i, initial);
    }
    frame.available -= changed * sizeof(FVM_Value);
    return FRE_OK;
}


/* [GC:] EN: Bound sparse length changes by the number of live slots, not by
 * the numeric length. Check every affected descriptor before any mutation.
 * RU: Ограничить изменение разреженного массива числом живых ячеек, а не
 * длиной. До любых правок проверить все затронутые дескрипторы. */
FREResult resize_array(FVM_Object &array, uint32_t prior, uint32_t length)
{
    const fvm_detail::map<fvm_detail::string, unsigned int>::entry *flag = array.attributes.get_entry("length");
    if (flag && (flag->second & FVM_PROPERTY_READ_ONLY))
    {
        return FRE_READ_ONLY;
    }
    if (array.watchers.get_entry("length"))
    {
        return FRE_ILLEGAL_STATE;
    }
    if (length < prior)
    {
        FVM_ExecutionWorkScope work(array.owner);
        for (const fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::entry *it =
            array.accessors.read_entries(); it; it = it->next)
        {
            unsigned long index;
            if (work.step() != FVM_OK)
            {
                return FRE_ILLEGAL_STATE;
            }
            if (fvm_as_index(it->first.c_str(), &index) && index >= length)
            {
                return FRE_ILLEGAL_STATE;
            }
        }
        for (const FVM_GCPropertyValues<fvm_detail::string>::entry *it =
            array.properties.read_entries(); it; it = it->next)
        {
            unsigned long index;
            if (work.step() != FVM_OK)
            {
                return FRE_ILLEGAL_STATE;
            }
            if (fvm_as_index(it->first.c_str(), &index) && index >= length)
            {
                return FRE_ILLEGAL_STATE;
            }
        }
        for (const fvm_detail::map<fvm_detail::string, unsigned int>::entry *it =
            array.attributes.read_entries(); it; it = it->next)
        {
            unsigned long index;
            if (work.step() != FVM_OK)
            {
                return FRE_ILLEGAL_STATE;
            }
            if (fvm_as_index(it->first.c_str(), &index) && index >= length)
            {
                return (it->second & FVM_PROPERTY_DONT_DELETE) ? FRE_READ_ONLY : FRE_ILLEGAL_STATE;
            }
        }
        for (const Slots::entry *it = array.indexed.read_entries(); it; it = it->next)
        {
            if (work.step() != FVM_OK)
            {
                return FRE_ILLEGAL_STATE;
            }
            if (it->first >= length)
            {
                char name[32];
                std::sprintf(name, "%lu", it->first);
                if (array.watchers.get_entry(name))
                {
                    return FRE_ILLEGAL_STATE;
                }
            }
        }
        if (work.step(array.indexed.size()) != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        const Slots::entry *it = array.indexed.read_entries();
        while (it)
        {
            const unsigned long index = it->first;
            it = it->next;
            if (index >= length)
            {
                array.indexed.erase(index);
            }
        }
    }
    fvm_value_number(&array.resource_result, length);
    return FRE_OK;
}


/* [GC:] EN: Copy counted strings to VM storage before publishing an element.
 * Consume the logical payload budget only after successful assignment.
 * RU: Скопировать строку в VM до публикации элемента. Учесть логический
 * бюджет только после успешного присваивания. */
FREResult retain_value(Frame &frame, FVM_Value &value, size_t cost)
{
    if (cost > frame.available)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    return result(fvm_native_result(frame.owner, FVM_OK, &value));
}
}
