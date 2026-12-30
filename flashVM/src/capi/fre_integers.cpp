/* Copyright (c) 2026 bhgv
 * EN: Expose signed and unsigned 32-bit integers through FlashVM's shared
 * numeric representation. Never narrow a fraction or out-of-range value.
 * RU: Представить знаковые и беззнаковые 32-битные целые общим числовым
 * типом FlashVM. Не сужать дроби и значения за границами диапазона.
 */
#include "fre_frame.hpp"
#include "../core/numeric_constants.h"
#include <cmath>

namespace
{


/* EN: Inside a callback, accept Boolean or an exact integer Number from
 * object. Inclusive lower and upper bounds are checked before converting to
 * the output type, excluding NaNs and infinities. Leave value intact on error.
 * RU: Внутри обработчика принять Boolean или точное целое Number из object.
 * Проверить включительные границы lower и upper до приведения типа, исключая
 * NaN и бесконечности. При ошибке не менять value. */
template <class Integer>
FREResult read_integer(FREObject object, Integer *value, double lower, double upper)
{
    if (!fvm_fre::current)
    {
        return FRE_WRONG_THREAD;
    }
    if (fvm_fre::holding_bytes())
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!value)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *entry = fvm_fre::current->find(object);
    if (!entry)
    {
        return FRE_INVALID_OBJECT;
    }
    if (entry->type == FVM_VALUE_BOOLEAN)
    {
        *value = entry->boolean ? 1 : 0;
        return FRE_OK;
    }
    if (entry->type != FVM_VALUE_NUMBER)
    {
        return FRE_TYPE_MISMATCH;
    }
    const double input = entry->number;
    if (!(input >= lower && input <= upper) || std::floor(input) != input)
    {
        return FRE_TYPE_MISMATCH;
    }
    *value = static_cast<Integer>(input);
    return FRE_OK;
}
}


/* EN: Read a callback-local object as a signed 32-bit value without wrapping.
 * RU: Прочитать локальный object в знаковый 32-битный value без переполнения. */
extern "C" FREResult FREGetObjectAsInt32(FREObject object, int32_t *value)
{
    return read_integer(object, value, FVM_INT32_MIN_NUMBER, FVM_INT32_MAX_NUMBER);
}


/* EN: Read a local object into unsigned value. Negative inputs fail.
 * RU: Прочитать локальный object в беззнаковый value. Отрицательные не допускаются. */
extern "C" FREResult FREGetObjectAsUint32(FREObject object, uint32_t *value)
{
    return read_integer(object, value, 0, FVM_UINT32_MAX_NUMBER);
}


/* EN: Retain the full signed value as a local Number in object. The shared
 * constructor enforces thread, output pointer and allocation checks.
 * RU: Сохранить знаковый value как локальный Number в object. Общий
 * конструктор проверяет поток, выходной указатель и бюджет. */
extern "C" FREResult FRENewObjectFromInt32(int32_t value, FREObject *object)
{
    return FRENewObjectFromDouble(static_cast<double>(value), object);
}


/* EN: Retain all bits of unsigned value in a local Number. Failure leaves
 * object unchanged, including on an exhausted call budget.
 * RU: Сохранить все биты беззнакового value в локальном Number. При отказе
 * object не меняется, в том числе при исчерпании бюджета вызова. */
extern "C" FREResult FRENewObjectFromUint32(uint32_t value, FREObject *object)
{
    return FRENewObjectFromDouble(static_cast<double>(value), object);
}
