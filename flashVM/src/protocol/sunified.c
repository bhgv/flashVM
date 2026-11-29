/* Copyright (c) 2026 bhgv
 * EN: Allocation-free UniBus S-record framing shared by runtimes and independent C SDKs.
 * RU: Обрамление S-записей UniBus без выделений для движков и самостоятельных SDK C.
 */
#include "flashvm/sorder.h"
#include "flashvm/sunified.h"
#include <string.h>

#define SHORT_TAG_BODY 30U          /* Largest N that fits in L <= 31 with CRC-8. */
#define MEDIUM_TAG_BODY 4093U       /* Largest N that fits in L <= 4095 with CRC-16. */
#define SHORT_RECORD 31U            /* Last short L value. */
#define MEDIUM_RECORD 4095U         /* Last medium L value. */
#define CRC8_POLY 0x1dUL            /* CRC-8/SAE-J1850 polynomial. */
#define CRC16_POLY 0x1021UL         /* CRC-16/IBM-3740 polynomial. */
#define CRC32C_REFLECTED 0x82f63b78UL /* Reflected CRC-32C polynomial. */


/* EN: Pick the shortest CRC width consistent with the encoded tag/body size.
 * RU: Выбрать кратчайшую ширину CRC по размеру кодированного тега и тела. */
static unsigned crc_width(size_t tag_body)
{
    if (tag_body <= SHORT_TAG_BODY)
    {
        return 1;
    }
    return tag_body <= MEDIUM_TAG_BODY ? 2 : 4;
}


/* EN: Update a CRC register with size bytes from data; width selects the fixed profile algorithm.
 * RU: Обновить регистр CRC по size байтам data; width задаёт алгоритм профиля. */
static unsigned long update_crc(unsigned width, unsigned long state, const unsigned char *data, size_t size)
{
    size_t i;
    unsigned bit;
    if (width == 4)
    {
        for (i = 0; i < size; ++i)
        {
            state ^= data[i];
            for (bit = 0; bit < 8; ++bit)
            {
                state = (state >> 1) ^ ((state & 1UL) ? CRC32C_REFLECTED : 0);
            }
        }
        return state;
    }
    {
        unsigned shift = width * 8U - 8U;
        unsigned long mask = (1UL << (shift + 8U)) - 1UL;
        unsigned long top = 1UL << (shift + 7U);
        unsigned long poly = width == 1 ? CRC8_POLY : CRC16_POLY;
        for (i = 0; i < size; ++i)
        {
            state ^= (unsigned long)data[i] << shift;
            for (bit = 0; bit < 8; ++bit)
            {
                state = ((state << 1) & mask) ^ ((state & top) ? poly : 0);
            }
        }
    }
    return state;
}


/* EN: Calculate the selected checksum across two consecutive byte spans.
 * RU: Посчитать выбранную CRC по двум последовательным участкам байтов. */
static unsigned long record_crc(unsigned width, const unsigned char *first, size_t first_size,
    const unsigned char *second, size_t second_size)
{
    unsigned long initial = width == 1 ? 0xffUL : width == 2 ? 0xffffUL : FVM_SRECORD_U32;
    unsigned long state = update_crc(width, initial, first, first_size);
    state = update_crc(width, state, second, second_size);
    return state ^ (width == 2 ? 0 : initial);
}


/* EN: Represent a host extent as two portable 32-bit limbs; reject sizes above UInt64.
 * RU: Представить размер хоста двумя переносимыми 32-битными частями; отклонить значения вне UInt64. */
static int extent_parts(size_t value, FVM_SOrdinal *out)
{
    unsigned i;
    out->low = 0;
    out->high = 0;
    for (i = 0; i < 4; ++i)
    {
        out->low |= (unsigned long)(value % 256U) << (8U * i);
        value /= 256U;
    }
    for (i = 0; i < 4; ++i)
    {
        out->high |= (unsigned long)(value % 256U) << (8U * i);
        value /= 256U;
    }
    return value == 0;
}


/* EN/RU: See sunified.h. / См. sunified.h. */
FVM_SResult fvm_sunified_write(unsigned long tag, const void *body, size_t size,
    void *out, size_t capacity, size_t *used)
{
    FVM_SInteger id;
    FVM_SOrdinal length;
    unsigned char header[FVM_SORDER_PREFIX_MAX];
    unsigned char tag_bytes[FVM_SRECORD_INTEGER_MAX];
    size_t tag_size, prefix_size, total, tag_body;
    unsigned width, i;
    unsigned long crc;
    unsigned char *write = (unsigned char *)out;
    if ((!body && size) || (!out && capacity) || !used || tag > FVM_SRECORD_U32)
    {
        return FVM_S_INVALID;
    }
    id.high = 0;
    id.low = tag;
    id.negative = 0;
    if (fvm_sinteger_write(&id, tag_bytes, sizeof(tag_bytes), &tag_size) != FVM_S_OK ||
        size > (size_t)-1 - tag_size)
    {
        return FVM_S_LIMIT;
    }
    tag_body = tag_size + size;
    width = crc_width(tag_body);
    if (tag_body > (size_t)-1 - width || !extent_parts(tag_body + width, &length) ||
        fvm_sordinal_write(&length, header, sizeof(header), &prefix_size) != FVM_S_OK ||
        tag_body + width > (size_t)-1 - prefix_size)
    {
        return FVM_S_LIMIT;
    }
    total = prefix_size + width + tag_body;
    if (out && capacity < total)
    {
        return FVM_S_LIMIT;
    }
    if (out)
    {
        crc = record_crc(width, tag_bytes, tag_size, (const unsigned char *)body, size);
        memcpy(write, header, prefix_size);
        for (i = 0; i < width; ++i)
        {
            write[prefix_size + i] = (unsigned char)(crc >> (8U * (width - i - 1U)));
        }
        memcpy(write + prefix_size + width, tag_bytes, tag_size);
        if (size)
        {
            memcpy(write + prefix_size + width + tag_size, body, size);
        }
    }
    *used = total;
    return FVM_S_OK;
}


/* EN/RU: See sunified.h. / См. sunified.h. */
FVM_SResult fvm_sunified_read(const void *input, size_t size, size_t limit, FVM_SUnified *view)
{
    const unsigned char *bytes = (const unsigned char *)input;
    FVM_SOrdinal ordinal;
    FVM_SUnified next;
    FVM_SInteger tag;
    FVM_SResult result;
    size_t prefix_size, tag_size, i;
    if (!view || !limit)
    {
        return FVM_S_INVALID;
    }
    result = fvm_sordinal_read(input, size, &ordinal, &prefix_size);
    if (result != FVM_S_OK)
    {
        return result;
    }
    next.length = 0;
    for (i = 1; i < prefix_size; ++i)
    {
        if (bytes[i] > limit || next.length > (limit - bytes[i]) / 256U)
        {
            return FVM_S_LIMIT;
        }
        next.length = next.length * 256U + bytes[i];
    }
    next.crc_width = next.length <= SHORT_RECORD ? 1 : next.length <= MEDIUM_RECORD ? 2 : 4;
    if (next.length <= next.crc_width || crc_width(next.length - next.crc_width) != next.crc_width)
    {
        return FVM_S_INVALID;
    }
    if (next.length > size - prefix_size)
    {
        return FVM_S_MORE;
    }
    next.crc = 0;
    for (i = 0; i < next.crc_width; ++i)
    {
        next.crc = (next.crc << 8) | bytes[prefix_size + i];
    }
    next.body = bytes + prefix_size + next.crc_width;
    next.body_size = next.length - next.crc_width;
    if (next.crc != record_crc(next.crc_width, next.body, next.body_size, NULL, 0))
    {
        return FVM_S_CHECKSUM;
    }
    if (fvm_sinteger_read(next.body, next.body_size, &tag, &tag_size) != FVM_S_OK || tag.negative || tag.high)
    {
        return FVM_S_INVALID;
    }
    next.body += tag_size;
    next.body_size -= tag_size;
    next.wire = bytes;
    next.size = prefix_size + next.length;
    next.tag = tag.low;
    next.crc5 = bytes[0] >> 3;
    *view = next;
    return FVM_S_OK;
}
