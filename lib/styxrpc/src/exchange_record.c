/* Copyright (c) 2026 bhgv
 * EN: Bind legacy mailbox kinds to the same unified S-record scalar encoding.
 * RU: Связать виды почтового ящика с единым форматом скалярных S-записей.
 */
#include "exchange_record.h"
#include "styxrpc/managed.h"
#include "styxrpc/named_srecord.h"
#include <string.h>

#define REAL_BYTES 8U /* Binary64 record payload. */
#define WORD_BYTES 4U /* Int32 record payload. */

static const unsigned char tags[] = {0, STYXRPC_SRECORD_INT32, STYXRPC_NAMED_NUMBER, STYXRPC_NAMED_BOOLEAN,
    STYXRPC_NAMED_TEXT, STYXRPC_NAMED_NULL, STYXRPC_NAMED_INT_REF}; /* Original kinds through REF. */


/* EN: Write bits as width network-order bytes in the supplied buffer.
 * RU: Записать биты в width байтах сетевого порядка. */
static void write_bits(uint64_t bits, unsigned char *out, size_t width)
{
    while (width)
    {
        out[--width] = (unsigned char)bits;
        bits >>= 8;
    }
}


/* EN: Accumulate a verified exact-width payload as unsigned bits.
 * RU: Собрать беззнаковые биты поля уже проверенной длины. */
static uint64_t read_bits(const unsigned char *bytes, size_t width)
{
    uint64_t bits = 0;
    for (size_t i = 0; i < width; ++i)
    {
        bits = (bits << 8) | bytes[i];
    }
    return bits;
}


/* EN/RU: See exchange_record.h. / См. exchange_record.h. */
FVM_SResult styxrpc_exchange_pack_record(StyxRpcExchangeKind kind, const void *data, size_t size,
    void *wire, size_t capacity, size_t *used)
{
    if (kind <= 0 || kind > STYXRPC_EXCHANGE_REF || (!data && size))
    {
        return FVM_S_INVALID;
    }
    unsigned char bits[REAL_BYTES];
    if (kind == STYXRPC_EXCHANGE_INT)
    {
        int64_t value;
        if (styxrpc_value_get_integer(STYXRPC_VALUE_INT, data, size, &value) != STYXRPC_OK ||
            value < INT32_MIN || value > INT32_MAX)
        {
            return FVM_S_INVALID;
        }
        write_bits((uint32_t)value, bits, WORD_BYTES);
        data = bits;
        size = WORD_BYTES;
    }
    else if (kind == STYXRPC_EXCHANGE_REAL)
    {
        double value;
        uint64_t exact;
        if (sizeof(value) != sizeof(exact) || styxrpc_value_get_real(data, size, &value) != STYXRPC_OK)
        {
            return FVM_S_INVALID;
        }
        memcpy(&exact, &value, sizeof(exact));
        write_bits(exact, bits, REAL_BYTES);
        data = bits;
        size = REAL_BYTES;
    }
    else if ((kind == STYXRPC_EXCHANGE_BOOL && (size != 1 || ((const unsigned char *)data)[0] > 1)) ||
        (kind == STYXRPC_EXCHANGE_NULL && size))
    {
        return FVM_S_INVALID;
    }
    return fvm_sunified_write(tags[kind], data, size, wire, capacity, used);
}


/* EN/RU: See exchange_record.h. / См. exchange_record.h. */
int styxrpc_exchange_record_value(const FVM_SUnified *view, unsigned char *scratch, size_t capacity,
    StyxRpcExchangeKind *kind, const void **data, size_t *size)
{
    *kind = STYXRPC_EXCHANGE_RECORD;
    *data = view->wire;
    *size = view->size;
    for (unsigned i = STYXRPC_EXCHANGE_INT; i <= STYXRPC_EXCHANGE_REF; ++i)
    {
        if (tags[i] == view->tag)
        {
            *kind = (StyxRpcExchangeKind)i;
            *data = view->body;
            *size = view->body_size;
            break;
        }
    }
    switch (*kind)
    {
    case STYXRPC_EXCHANGE_INT:
    {
        if (*size != WORD_BYTES)
        {
            return 0;
        }
        const uint64_t bits = read_bits(view->body, WORD_BYTES);
        const int64_t value = bits <= INT32_MAX ? (int64_t)bits : -1 - (int64_t)(UINT32_MAX - bits);
        *data = scratch;
        return styxrpc_value_integer(STYXRPC_VALUE_INT, value, scratch, capacity, size) == STYXRPC_OK;
    }
    case STYXRPC_EXCHANGE_REAL:
    {
        if (*size != REAL_BYTES || sizeof(double) != sizeof(uint64_t))
        {
            return 0;
        }
        const uint64_t bits = read_bits(view->body, REAL_BYTES);
        double value;
        memcpy(&value, &bits, sizeof(bits));
        *data = scratch;
        return styxrpc_value_real(value, scratch, capacity, size) == STYXRPC_OK;
    }
    case STYXRPC_EXCHANGE_BOOL:
        return *size == 1 && view->body[0] <= 1;
    case STYXRPC_EXCHANGE_NULL:
        return !*size;
    default:
        return 1;
    }
}
