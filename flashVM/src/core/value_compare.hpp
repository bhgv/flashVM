/* Copyright (c) 2026 bhgv
 * EN: Share strict value equality across ActionScript runtimes.
 * RU: Переиспользовать строгое сравнение значений между движками ActionScript.
 */
#ifndef FVM_CORE_VALUE_COMPARE_HPP
#define FVM_CORE_VALUE_COMPARE_HPP
#include "../standard/string_order.hpp"


/* EN: Compare same-type values without coercion or callbacks. NaN compares
 * unequal, strings use counted text, and objects use identity.
 * RU: Сравнить значения одного типа без преобразований и вызовов. NaN
 * не равен NaN, строки сравниваются с длиной, объекты по идентичности. */
inline bool fvm_values_strict_equal(const FVM_Value &left, const FVM_Value &right)
{
    if (left.type != right.type)
    {
        return false;
    }
    switch (left.type)
    {
    case FVM_VALUE_UNDEFINED:
    case FVM_VALUE_NULL:
        return true;
    case FVM_VALUE_BOOLEAN:
        return (left.boolean != 0) == (right.boolean != 0);
    case FVM_VALUE_NUMBER:
        return left.number == right.number;
    case FVM_VALUE_STRING:
    {
        int order = 0;
        return fvm_string_order(left, right, order) == FVM_OK && order == 0;
    }
    case FVM_VALUE_OBJECT:
        return left.object == right.object;
    }
    return false;
}
#endif
