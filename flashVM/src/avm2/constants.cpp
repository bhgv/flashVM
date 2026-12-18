/* Copyright (c) 2026 bhgv
 * EN: Decode scalar ABC constants and recognize the profile's public names.
 * RU: Декодировать скалярные константы ABC и публичные имена профиля.
 */
#include "constants.hpp"
#include "xml_names.hpp"
#include "reader.hpp"
#include "../avm1/number_decode.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Count storage against the caller's remaining limit before allocating.
 * RU: Проверить число записей count по оставшемуся бюджету до выделения. */
bool charge(size_t &remaining, unsigned long count, size_t width)
{
    if (count > remaining / width)
    {
        return false;
    }
    remaining -= (size_t)count * width;
    return true;
}


/* EN: Read one four-byte little-endian word from reader into out.
 * RU: Прочитать одно четырёхбайтовое число little-endian из reader в out. */
bool word(FVM_ABCReader &reader, unsigned long &out)
{
    out = 0;
    for (unsigned int shift = 0; shift < 32; shift += 8)
    {
        unsigned int byte;
        if (!reader.byte(byte))
        {
            return false;
        }
        out |= (unsigned long)byte << shift;
    }
    return true;
}


/* EN: Decode explicit entries of kind into values backed by the ABC image.
 * RU: Декодировать явные записи kind в values, заимствуя байты ABC. */
FVM_Result read_values(const unsigned char *data, size_t size, const FVM_ABCPool &pool,
                       FVM_ABC::Pool kind, fvm_detail::vector<FVM_Value> &values)
{
    values.resize(pool.count);
    FVM_ABCReader reader(data, size, pool.offset);
    for (unsigned long i = 1; i < pool.count; ++i)
    {
        unsigned long value, high;
        if (kind == FVM_ABC::Doubles)
        {
            if (!word(reader, value) || !word(reader, high))
            {
                return FVM_INVALID_ARGUMENT;
            }
            fvm_value_number(&values[i], fvm_avm1_decode_double(high, value));
        }
        else if (kind == FVM_ABC::Strings)
        {
            if (!reader.number(value))
            {
                return FVM_INVALID_ARGUMENT;
            }
            const char *text = reinterpret_cast<const char *>(data + reader.offset());
            if (!reader.skip(value) || fvm_value_string_bytes(&values[i], text, value) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        else
        {
            if (!reader.number(value, 15))
            {
                return FVM_INVALID_ARGUMENT;
            }
            const double number = kind == FVM_ABC::Integers && (value & FVM_UINT32_SIGN_BIT) ?
                (double)value - FVM_UINT32_MODULUS : (double)value;
            fvm_value_number(&values[i], number);
        }
    }
    return FVM_OK;
}


}


/* EN/RU: See constants.hpp. / См. constants.hpp. */
FVM_Result read_constants(const unsigned char *data, size_t size, const FVM_ABCLayout &layout,
                          size_t &limit, Constants &out)
{
    using namespace FVM_ABC;
    fvm_detail::vector<FVM_Value> *values[] = {&out.integers, &out.uints, &out.doubles, &out.strings};
    for (unsigned int i = Integers; i <= Strings; ++i)
    {
        if (!charge(limit, layout.pool[i].count, sizeof(FVM_Value)))
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    for (unsigned int i = Integers; i <= Strings; ++i)
    {
        const FVM_Result result = read_values(data, size, layout.pool[i], static_cast<Pool>(i), *values[i]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return read_names(data, size, layout, out.strings, limit, out.names);
}


/* EN/RU: See constants.hpp. / См. constants.hpp. */
FVM_Result constant_value(const Constants &constants, unsigned int kind, unsigned long index, FVM_Value &out,
                          bool &namespace_literal)
{
    namespace_literal = false;
    const fvm_detail::vector<FVM_Value> *pool = 0;
    fvm_value_undefined(&out);
    switch (kind)
    {
    case FVM_ABC_NAMESPACE:
    case FVM_ABC_PACKAGE_NS:
    case FVM_ABC_PACKAGE_INTERNAL:
    case FVM_ABC_PROTECTED_NS:
    case FVM_ABC_EXPLICIT_NS:
    case FVM_ABC_STATIC_PROTECTED_NS:
    case FVM_ABC_PRIVATE_NS:
    {
        /* EN: A namespace default's kind selects the pool. The entry supplies its URI.
         * RU: Вид значения Namespace выбирает пул. URI берётся из записи пула. */
        if (!index || index >= constants.names.spaces.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned long uri = constants.names.spaces[index].uri;
        out = uri ? constants.strings[uri] : empty_xml_uri();
        namespace_literal = true;
        return FVM_OK;
    }
    case FVM_ABC_UNDEFINED:
        return FVM_OK;
    case FVM_ABC_NULL:
        out.type = FVM_VALUE_NULL;
        return FVM_OK;
    case FVM_ABC_TRUE:
    case FVM_ABC_FALSE:
        fvm_value_boolean(&out, kind == FVM_ABC_TRUE);
        return FVM_OK;
    case FVM_ABC_UTF8:
        pool = &constants.strings;
        break;
    case FVM_ABC_INTEGER:
        pool = &constants.integers;
        break;
    case FVM_ABC_UINTEGER:
        pool = &constants.uints;
        break;
    case FVM_ABC_DOUBLE:
        pool = &constants.doubles;
        break;
    default:
        return FVM_UNSUPPORTED;
    }
    if (!index)
    {
        if (kind == FVM_ABC_UTF8)
        {
            return fvm_value_string(&out, "");
        }
        default_value(kind == FVM_ABC_DOUBLE ? NumberType : IntType, out);
        return FVM_OK;
    }
    if (index >= pool->size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = (*pool)[index];
    return FVM_OK;
}
}
