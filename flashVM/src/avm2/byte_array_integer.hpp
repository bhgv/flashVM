/* Copyright (c) 2027 bhgv
 * EN: Shared descriptors and decoding of native fixed integer ByteArray methods.
 * RU: Общие описания и декодирование встроенных целочисленных методов ByteArray.
 */
#ifndef FVM_AVM2_BYTE_ARRAY_INTEGER_HPP
#define FVM_AVM2_BYTE_ARRAY_INTEGER_HPP
#include "byte_array.hpp"

namespace fvm_avm2
{
/* EN: One admitted fixed integer/Boolean method; no guest dispatch.
 * RU: Один допущенный фиксированный числовой/логический метод без гостя. */
struct ByteArrayIntegerMethod
{
    size_t width;     /* Field width in bytes / Размер поля в байтах. */
    bool input;       /* True for read / Чтение. */
    bool boolean;     /* Boolean rather than integer / Логический тип. */
    bool signed_word; /* Signed integer rather than unsigned / Знаковое целое. */
};


/* EN: Find an exact supported native method key using the ordinary dispatch
 * table. Leave out unchanged for all remaining methods.
 * RU: Найти точный встроенный метод key в обычной таблице. Для остальных
 * методов out неизменен. */
bool byte_array_integer_method(const FVM_Value &key, ByteArrayIntegerMethod &out);


/* EN: Convert a checked fixed field to the same value as native AS3.
 * RU: Преобразовать проверенное поле в то же значение, что и встроенный AS3. */
void decode_byte_integer(const ByteArrayIntegerMethod &method, uint64_t bits, FVM_Value &out);
}
#endif
