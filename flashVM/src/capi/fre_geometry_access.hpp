/* Copyright (c) 2027 bhgv
 * [GC:] EN: Shared transaction for checked coordinate methods and properties.
 * RU: Общая транзакция для методов и свойств координат.
 */
#ifndef FVM_FRE_GEOMETRY_ACCESS_HPP
#define FVM_FRE_GEOMETRY_ACCESS_HPP
#include "fre_frame.hpp"
#include "flashvm/property.h"

namespace fvm_fre
{


/* [GC:] EN: Snapshot every scalar and preflight all writable fields before
 * computing any changes. Do not execute accessors or inherited methods.
 * RU: Скопировать все числа и проверить возможность записи до вычисления
 * изменений. Не вызывать аксессоры и унаследованные методы. */
inline FREResult coordinates(const FVM_Object &object, unsigned fields, unsigned writes, double *out)
{
    for (unsigned i = 0; i < fields; ++i)
    {
        const char *key = fvm_fre::coordinate_name(i);
        const FVM_Value *value = object.properties.get(key);
        const unsigned flags = object.attributes.get_entry(key) ? object.attributes.get_entry(key)->second : 0U;
        if (object.watchers.get_entry(key) || object.accessors.get_entry(key) ||
            object.methods.find(key) != object.methods.end() || (flags & ~FVM_PROPERTY_VALID_FLAGS))
        {
            return FRE_ILLEGAL_STATE;
        }
        if (!value || value->metatable || !fvm_fre::coordinate_value(*value))
        {
            return FRE_TYPE_MISMATCH;
        }
        if ((writes & (1U << i)) && (flags & FVM_PROPERTY_READ_ONLY))
        {
            return FRE_READ_ONLY;
        }
        out[i] = value->number;
    }
    return FRE_OK;
}


/* [GC:] EN: Return a rooted result or commit the scalar fields selected by writes.
 * Prepare every key before the first write. Nonfinite results are refused.
 * RU: Выдать результат с корнем или обновить выбранные маской writes поля. Подготовить
 * ключи до первой записи. Отклонить неконечные результаты. */
inline FREResult finish_geometry(Frame &frame, FVM_ExecutionWorkScope &work, FVM_Object &object,
    unsigned fields, unsigned writes, const double *values, FREObject *out)
{
    FVM_Value result[4];
    for (unsigned i = 0; i < fields; ++i)
    {
        fvm_value_number(result+i,values[i]);
        if (!fvm_fre::coordinate_value(result[i]))
        {
            return FRE_INVALID_ARGUMENT;
        }
    }
    if (!writes)
    {
        return out ? fvm_fre::store_geometry(frame,work,fields==4,result,out) : FRE_OK;
    }
    const fvm_detail::string keys[] = {"x","y","width","height"};
    for (unsigned i = 0; i < fields; ++i)
    {
        if (writes & (1U << i))
        {
            object.properties.set(keys[i],result[i]);
        }
    }
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}
}
#endif
