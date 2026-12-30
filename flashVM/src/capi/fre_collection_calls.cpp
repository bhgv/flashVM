/* Copyright (c) 2026 bhgv
 * [GC:] EN: Public FRE collection operations on the callback thread.
 * RU: Открытые операции FRE над коллекциями в потоке обработчика.
 */
#include "fre_collections.hpp"
#include "../core/property_lookup.hpp"
#include "flashvm/property.h"
#include <cstdio>

using namespace fvm_fre_collections;
using fvm_fre::Frame;
using fvm_avm2::VectorValue;
const uint32_t MaxIndex = 0xfffffffeU; /* Last Array index / Последний индекс Array. */


/* EN/RU: Contract in fre_values.h. / Договор в fre_values.h. */
extern "C" FREResult FREGetArrayLength(FREObject token, uint32_t *out)
{
    try
    {
        FVM_Object *array = 0;
        VectorValue *vector = 0;
        uint32_t length = 0;
        const FREResult status = resolve(token, array, vector, length);
        if (status != FRE_OK)
        {
            return status;
        }
        if (!out)
        {
            return FRE_INVALID_ARGUMENT;
        }
        *out = length;
        return FRE_OK;
    }
    catch (...)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
}


/* [GC:] EN/RU: Contract in fre_values.h. / Договор в fre_values.h. */
extern "C" FREResult FREGetArrayElementAt(FREObject token, uint32_t index, FREObject *out)
{
    try
    {
        FVM_Object *array = 0;
        VectorValue *vector = 0;
        uint32_t length = 0;
        const FREResult status = resolve(token, array, vector, length);
        if (status != FRE_OK)
        {
            return status;
        }
        if (!out || (vector && index >= length))
        {
            return FRE_INVALID_ARGUMENT;
        }
        const FVM_Value *value = 0;
        if (vector)
        {
            value = &vector->elements[index];
        }
        else
        {
            char name[16];
            std::sprintf(name, "%lu", static_cast<unsigned long>(index));
            const FREResult policy = index_policy(*array, name, false);
            if (policy != FRE_OK)
            {
                return policy;
            }
            value = index < length ? array->indexed.get(index) : 0;
        }
        return value && value->type != FVM_VALUE_UNDEFINED ?
            fvm_fre::current->store(*value, out, true) : missing(out);
    }
    catch (...)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
}


/* [GC:] EN/RU: Contract in fre_values.h. / Договор в fre_values.h. */
extern "C" FREResult FRESetArrayLength(FREObject token, uint32_t length)
{
    try
    {
        FVM_Object *array = 0;
        VectorValue *vector = 0;
        uint32_t prior = 0;
        const FREResult status = resolve(token, array, vector, prior);
        if (status != FRE_OK)
        {
            return status;
        }
        return vector ? resize_vector(*fvm_fre::current, *vector, length, 0) :
            resize_array(*array, prior, length);
    }
    catch (...)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
}


/* [GC:] EN/RU: Contract in fre_values.h. / Договор в fre_values.h. */
extern "C" FREResult FRESetArrayElementAt(FREObject token, uint32_t index, FREObject handle)
{
    try
    {
        FVM_Object *array = 0;
        VectorValue *vector = 0;
        uint32_t length = 0;
        const FREResult status = resolve(token, array, vector, length);
        if (status != FRE_OK)
        {
            return status;
        }
        Frame &frame = *fvm_fre::current;
        const FVM_Value *entry = frame.find(handle);
        if (!entry)
        {
            return FRE_INVALID_OBJECT;
        }
        FVM_Value value = *entry;
        size_t cost = value.type == FVM_VALUE_STRING ? value.string_size + 1U : 0;
        if (vector)
        {
            if (index > length || index > MaxIndex)
            {
                return FRE_INVALID_ARGUMENT;
            }
            if (index == length && vector->fixed)
            {
                return FRE_READ_ONLY;
            }
            if (!matches(frame.owner, vector->type, value))
            {
                return FRE_TYPE_MISMATCH;
            }
            const FREResult kept = retain_value(frame, value, cost);
            if (kept != FRE_OK)
            {
                return kept;
            }
            if (index == length)
            {
                const FREResult grown = resize_vector(frame, *vector, length + 1U, cost);
                if (grown != FRE_OK)
                {
                    return grown;
                }
            }
            vector->elements.set(index, value);
        }
        else
        {
            if (index > MaxIndex)
            {
                return FRE_INVALID_ARGUMENT;
            }
            char name[16];
            std::sprintf(name, "%lu", static_cast<unsigned long>(index));
            const FREResult policy = index_policy(*array, name, true);
            if (policy != FRE_OK)
            {
                return policy;
            }
            if (index >= length)
            {
                const fvm_detail::map<fvm_detail::string, unsigned int>::entry *flag =
                    array->attributes.get_entry("length");
                if (flag && (flag->second & FVM_PROPERTY_READ_ONLY))
                {
                    return FRE_READ_ONLY;
                }
                if (array->watchers.get_entry("length"))
                {
                    return FRE_ILLEGAL_STATE;
                }
            }
            if (!array->indexed.get(index))
            {
                cost += sizeof(FVM_Value);
            }
            const FREResult kept = retain_value(frame, value, cost);
            if (kept != FRE_OK)
            {
                return kept;
            }
            array->indexed.set(index, value);
            fvm_property_clear_versions(frame.owner, array, name);
            if (index >= length)
            {
                fvm_value_number(&array->resource_result, index + 1U);
            }
        }
        frame.available -= cost;
        return FRE_OK;
    }
    catch (...)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
}
