/* Copyright (c) 2026 bhgv
 * EN: Encode and decode bounded binary snapshots in a portable VM graph.
 * RU: Кодирование и чтение ограниченных двоичных снимков в переносимом графе VM.
 */
#include "retained_bytes.hpp"
#include "../core/runtime.hpp"
#include "../core/source_origin.hpp"
#include "../core/string_internal.hpp"
#include "flashvm/table.h"

namespace
{


/* EN: Decode one digit of the canonical hexadecimal alphabet.
 * RU: Прочитать одну цифру канонического шестнадцатеричного алфавита. */
int nibble(unsigned char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    return value >= 'a' && value <= 'f' ? value - 'a' + 10 : -1;
}
}

namespace fvm_swf
{


/* [GC:] EN/RU: See retained_bytes.hpp. / См. retained_bytes.hpp. */
FVM_Result store_block(FVM_Context *c, FVM_Object *blocks, unsigned long index, const unsigned char *bytes, size_t size,
    const FVM_DebugOrigin *origin)
{
    if (size > ((size_t)-1 - 1) / 2)
    {
        return FVM_UNSUPPORTED;
    }
    const char *digits = "0123456789abcdef";
    fvm_detail::vector<char> hex(size * 2 + 1);
    for (size_t i = 0; i < size; ++i)
    {
        hex[i * 2] = digits[bytes[i] >> 4];
        hex[i * 2 + 1] = digits[bytes[i] & 15];
    }
    hex[size * 2] = 0;
    FVM_Value value;
    fvm_value_string(&value, hex.begin());
    const FVM_Result result = fvm_table_set_index(c, blocks, index, &value);
    if (result == FVM_OK && origin && origin->image && origin->size)
    {
        const fvm_detail::map<unsigned long, FVM_Value>::const_iterator stored = blocks->indexed.find(index);
        if (stored != blocks->indexed.end() && stored->second.type == FVM_VALUE_STRING)
        {
            fvm_debug_remember_block(c, stored->second.string, *origin);
        }
    }
    return result;
}


/* [GC:] EN/RU: See retained_bytes.hpp. / См. retained_bytes.hpp. */
FVM_Result load_block(const FVM_Value &value, size_t limit, fvm_detail::vector<unsigned char> &out)
{
    if (value.type != FVM_VALUE_STRING || !value.string)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t size = fvm_string_size(value);
    if (!size || size % 2 || size / 2 > limit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out.resize(size / 2);
    for (size_t i = 0; i < out.size(); ++i)
    {
        const int hi = nibble((unsigned char)value.string[i * 2]);
        const int lo = nibble((unsigned char)value.string[i * 2 + 1]);
        if (hi < 0 || lo < 0)
        {
            return FVM_INVALID_ARGUMENT;
        }
        out[i] = (unsigned char)(hi * 16 + lo);
    }
    return FVM_OK;
}
}
