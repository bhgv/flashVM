/* Copyright (c) 2026 bhgv
 * EN: Decode scalar ABC constants and recognize the profile's public names.
 * RU: Декодировать скалярные константы ABC и публичные имена профиля.
 */
#include "constants.hpp"
#include "reader.hpp"
#include "../avm1/number_decode.hpp"
#include <cstring>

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


/* EN: Match an exact counted source name with the trusted identifier name.
 * RU: Сравнить имя из ABC с доверенным именем name с учётом длины. */
bool matches(const FVM_Value &text, const char *name, size_t size)
{
    return fvm_value_string_size(&text) == size && std::memcmp(text.string, name, size) == 0;
}


/* EN: Read namespace membership and classify public names. Dynamic names
 * remain unbound. All edges used by the classifier must be in their pools.
 * RU: Прочитать пространства имён и распознать публичные имена. Динамические
 * имена не связываются. Проверить границы всех используемых индексов. */
FVM_Result read_names(const unsigned char *data, size_t size, const FVM_ABCLayout &layout, Constants &out)
{
    const FVM_ABCPool &ns = layout.pool[FVM_ABC::Namespaces];
    const FVM_ABCPool &sets = layout.pool[FVM_ABC::NamespaceSets];
    const FVM_ABCPool &names = layout.pool[FVM_ABC::Multinames];
    fvm_detail::vector<unsigned char> public_ns(ns.count);
    fvm_detail::vector<unsigned char> public_set(sets.count);
    out.public_names.resize(names.count);
    FVM_ABCReader ns_reader(data, size, ns.offset);
    for (unsigned long i = 1; i < ns.count; ++i)
    {
        unsigned int kind;
        unsigned long uri;
        if (!ns_reader.byte(kind) || !ns_reader.number(uri) || (uri && uri >= out.strings.size()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        public_ns[i] = (kind == 0x08 || kind == 0x16) &&
            (!uri || !fvm_value_string_size(&out.strings[uri]));
    }
    FVM_ABCReader set_reader(data, size, sets.offset);
    for (unsigned long i = 1; i < sets.count; ++i)
    {
        unsigned long count;
        if (!set_reader.number(count))
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (unsigned long j = 0; j < count; ++j)
        {
            unsigned long id;
            if (!set_reader.number(id) || !id || id >= ns.count)
            {
                return FVM_INVALID_ARGUMENT;
            }
            public_set[i] |= public_ns[id];
        }
    }
    FVM_ABCReader name_reader(data, size, names.offset);
    for (unsigned long i = 1; i < names.count; ++i)
    {
        FVM_ABCName name;
        if (!fvm_abc_name(name_reader, name))
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned long text;
        bool is_public;
        if (name.kind == 0x07 || name.kind == 0x0d)
        {
            if (!name.first || name.first >= ns.count)
            {
                return FVM_INVALID_ARGUMENT;
            }
            text = name.second;
            is_public = name.kind == 0x07 && public_ns[name.first];
        }
        else if (name.kind == 0x09 || name.kind == 0x0e)
        {
            if (!name.second || name.second >= sets.count)
            {
                return FVM_INVALID_ARGUMENT;
            }
            text = name.first;
            is_public = name.kind == 0x09 && public_set[name.second];
        }
        else
        {
            continue;
        }
        if (text && text >= out.strings.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (text && is_public)
        {
            if (matches(out.strings[text], "trace", 5))
            {
                out.public_names[i] = TraceName;
            }
            else if (matches(out.strings[text], "void", 4))
            {
                out.public_names[i] = VoidName;
            }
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
    for (unsigned int i = Integers; i <= Multinames; ++i)
    {
        if (!charge(limit, layout.pool[i].count, i <= Strings ? sizeof(FVM_Value) : sizeof(unsigned char)))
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
    return read_names(data, size, layout, out);
}
}
