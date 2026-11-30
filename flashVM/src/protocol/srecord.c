/* Copyright (c) 2026 bhgv
 * EN: Portable canonical integer fields for UniBus tags and typed payloads.
 * RU: Переносимые канонические целые для тегов UniBus и типизированных тел.
 */
#include "flashvm/srecord.h"
#include <string.h>


/* Compute canonical integer width while dividing a portable magnitude by 128. */
static size_t integer_size(FVM_SInteger value)
{
    size_t count = 1;
    while (value.high || value.low > FVM_SRECORD_FIRST_MASK)
    {
        value.low = ((value.low >> 7) | (value.high << 25)) & FVM_SRECORD_U32;
        value.high >>= 7;
        ++count;
    }
    return count;
}


/* Encode in temporary storage first, making insufficient-capacity rejection atomic. */
FVM_SResult fvm_sinteger_write(const FVM_SInteger *value, unsigned char *out, size_t capacity, size_t *used)
{
    unsigned char bytes[FVM_SRECORD_INTEGER_MAX];
    FVM_SInteger part;
    size_t count, i;
    if (!value || !out || !used || value->high > FVM_SRECORD_U32 || value->low > FVM_SRECORD_U32 ||
        (value->negative != 0 && value->negative != 1) || (value->negative && !value->high && !value->low))
    {
        return FVM_S_INVALID;
    }
    count = integer_size(*value);
    if (capacity < count)
    {
        return FVM_S_LIMIT;
    }
    part = *value;
    for (i = count; i > 1; --i)
    {
        bytes[i - 1] = (unsigned char)(part.low & FVM_SRECORD_NEXT_MASK);
        part.low = ((part.low >> 7) | (part.high << 25)) & FVM_SRECORD_U32;
        part.high >>= 7;
    }
    bytes[0] = (unsigned char)(part.low | (value->negative ? FVM_SRECORD_SIGN : 0));
    bytes[count - 1] |= FVM_SRECORD_FINAL;
    memcpy(out, bytes, count);
    *used = count;
    return FVM_S_OK;
}


/* Reject overflow, redundant groups and negative zero without publishing partial values. */
FVM_SResult fvm_sinteger_read(const unsigned char *in, size_t size, FVM_SInteger *value, size_t *used)
{
    FVM_SInteger result;
    size_t i;
    unsigned int byte;
    if ((!in && size) || !value || !used)
    {
        return FVM_S_INVALID;
    }
    if (!size)
    {
        return FVM_S_MORE;
    }
    result.high = 0;
    result.low = in[0] & FVM_SRECORD_FIRST_MASK;
    result.negative = (in[0] & FVM_SRECORD_SIGN) != 0;
    for (i = 0; i < size && i < FVM_SRECORD_INTEGER_MAX; ++i)
    {
        byte = in[i];
        if (i)
        {
            if (result.high > FVM_SRECORD_SHIFT_LIMIT)
            {
                return FVM_S_INVALID;
            }
            result.high = ((result.high << 7) | (result.low >> 25)) & FVM_SRECORD_U32;
            result.low = ((result.low << 7) | (byte & FVM_SRECORD_NEXT_MASK)) & FVM_SRECORD_U32;
        }
        if (byte & FVM_SRECORD_FINAL)
        {
            if ((result.negative && !result.high && !result.low) || integer_size(result) != i + 1)
            {
                return FVM_S_INVALID;
            }
            *value = result;
            *used = i + 1;
            return FVM_S_OK;
        }
    }
    return i == FVM_SRECORD_INTEGER_MAX ? FVM_S_INVALID : FVM_S_MORE;
}
