/* Copyright (c) 2026 bhgv
 * EN: Allocation-free UniBus S-record framing shared by runtimes and independent C SDKs.
 * RU: Обрамление S-записей UniBus без выделений для движков и самостоятельных SDK C.
 */
#include "flashvm/sorder.h"
#include "flashvm/sunified.h"
#include "srecord_prefix.h"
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


/* EN: Start or finish the CRC for the selected wire width.
 * RU: Задать начальное значение или финальный XOR для выбранной CRC. */
static unsigned long crc_initial(unsigned width)
{
    return width == 1 ? 0xffUL : width == 2 ? 0xffffUL : FVM_SRECORD_U32;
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


/* EN: Build the common wire frame with a tag and two borrowed body spans.
 * max_body counts the encoded tag and both spans. A null output measures size.
 * RU: Собрать общий кадр с тегом и двумя заимствованными участками тела.
 * max_body считает тег и оба участка. NULL вместо буфера позволяет узнать размер. */
static FVM_SResult write_record(unsigned long tag, const void *first, size_t first_size,
    const void *second, size_t second_size, void *out, size_t capacity, size_t max_body, size_t *used)
{
    FVM_SInteger id;
    FVM_SOrdinal length;
    unsigned char header[FVM_SORDER_PREFIX_MAX];
    unsigned char tag_bytes[FVM_SRECORD_INTEGER_MAX];
    size_t tag_size, prefix_size, total, tag_body, offset;
    unsigned width, i;
    unsigned long crc, initial;
    unsigned char *write = (unsigned char *)out;
    if ((!first && first_size) || (!second && second_size) || (!out && capacity) || !used || tag > FVM_SRECORD_U32)
    {
        return FVM_S_INVALID;
    }
    id.high = 0;
    id.low = tag;
    id.negative = 0;
    if (fvm_sinteger_write(&id, tag_bytes, sizeof(tag_bytes), &tag_size) != FVM_S_OK ||
        tag_size > max_body || first_size > max_body - tag_size || second_size > max_body - tag_size - first_size)
    {
        return FVM_S_LIMIT;
    }
    tag_body = tag_size + first_size + second_size;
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
        initial = crc_initial(width);
        crc = update_crc(width, initial, tag_bytes, tag_size);
        crc = update_crc(width, crc, (const unsigned char *)first, first_size);
        crc = update_crc(width, crc, (const unsigned char *)second, second_size) ^
            (width == 2 ? 0 : initial);
        memcpy(write, header, prefix_size);
        for (i = 0; i < width; ++i)
        {
            write[prefix_size + i] = (unsigned char)(crc >> (8U * (width - i - 1U)));
        }
        offset = prefix_size + width;
        memcpy(write + offset, tag_bytes, tag_size);
        offset += tag_size;
        if (first_size)
        {
            memcpy(write + offset, first, first_size);
        }
        if (second_size)
        {
            memcpy(write + offset + first_size, second, second_size);
        }
    }
    *used = total;
    return FVM_S_OK;
}


/* EN/RU: See sunified.h. / См. sunified.h. */
FVM_SResult fvm_sunified_write(unsigned long tag, const void *body, size_t size,
    void *out, size_t capacity, size_t *used)
{
    return write_record(tag, body, size, NULL, 0, out, capacity, (size_t)-1, used);
}


/* EN/RU: See srecord.h. / См. srecord.h. */
FVM_SResult fvm_srecord_write_pair(unsigned long tag, const void *first, size_t first_size,
    const void *second, size_t second_size, unsigned char *out, size_t capacity, size_t *used)
{
    if (!out)
    {
        return FVM_S_INVALID;
    }
    return write_record(tag, first, first_size, second, second_size, out, capacity, FVM_SRECORD_BODY_MAX, used);
}


/* EN/RU: See srecord.h. / См. srecord.h. */
FVM_SResult fvm_srecord_write(unsigned long tag, const void *payload, size_t size,
    unsigned char *out, size_t capacity, size_t *used)
{
    return fvm_srecord_write_pair(tag, payload, size, NULL, 0, out, capacity, used);
}


/* EN: Validate the length prefix and return CRC width and frame geometry.
 * Limit counts L. A complete prefix is sufficient. The input is borrowed.
 * RU: Проверить префикс длины, вернуть ширину CRC и размеры кадра.
 * Limit считает L. Достаточно полного префикса. Вход заимствуется. */
static FVM_SResult read_prefix(const unsigned char *bytes, size_t size, size_t limit,
    size_t *prefix_size, size_t *length, unsigned *width)
{
    FVM_SOrdinal ordinal;
    size_t i;
    FVM_SResult result = fvm_sordinal_read(bytes, size, &ordinal, prefix_size);
    if (result != FVM_S_OK)
    {
        return result;
    }
    *length = 0;
    for (i = 1; i < *prefix_size; ++i)
    {
        if (bytes[i] > limit || *length > (limit - bytes[i]) / 256U)
        {
            return FVM_S_LIMIT;
        }
        *length = *length * 256U + bytes[i];
    }
    *width = *length <= SHORT_RECORD ? 1 : *length <= MEDIUM_RECORD ? 2 : 4;
    if (*length <= *width || crc_width(*length - *width) != *width)
    {
        return FVM_S_INVALID;
    }
    if (*length > (size_t)-1 - *prefix_size)
    {
        return FVM_S_LIMIT;
    }
    return FVM_S_OK;
}


/* EN/RU: See srecord_prefix.h. / См. srecord_prefix.h. */
FVM_SResult fvm_srecord_extent(const void *input, size_t size, size_t body_limit, size_t *extent)
{
    size_t prefix_size, length;
    unsigned width;
    FVM_SResult result = read_prefix((const unsigned char *)input, size, body_limit + 4U,
        &prefix_size, &length, &width);
    if (result == FVM_S_OK)
    {
        if (length - width > body_limit)
        {
            return FVM_S_LIMIT;
        }
        *extent = prefix_size + length;
    }
    return result;
}


/* EN: Read once, with a limit on L or on tag plus payload.
 * RU: Проверить запись за один проход с лимитом L либо тега и тела. */
static FVM_SResult read_record(const unsigned char *bytes, size_t size, size_t limit,
    int count_crc, FVM_SUnified *view)
{
    FVM_SUnified next;
    FVM_SInteger tag;
    FVM_SResult result;
    unsigned long initial, actual;
    size_t prefix_size, tag_size, i;
    result = read_prefix(bytes, size, count_crc ? limit : limit + 4U, &prefix_size, &next.length, &next.crc_width);
    if (result != FVM_S_OK)
    {
        return result;
    }
    if (!count_crc && next.length - next.crc_width > limit)
    {
        return FVM_S_LIMIT;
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
    initial = crc_initial(next.crc_width);
    actual = update_crc(next.crc_width, initial, next.body, next.body_size) ^
        (next.crc_width == 2 ? 0 : initial);
    if (next.crc != actual)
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


/* EN/RU: See sunified.h. / См. sunified.h. */
FVM_SResult fvm_sunified_read(const void *input, size_t size, size_t limit, FVM_SUnified *view)
{
    if (!view || !limit)
    {
        return FVM_S_INVALID;
    }
    return read_record((const unsigned char *)input, size, limit, 1, view);
}


/* EN/RU: See srecord.h. / См. srecord.h. */
FVM_SResult fvm_srecord_read(const void *input, size_t size, size_t limit, FVM_SRecord *view, size_t *used)
{
    FVM_SUnified record;
    FVM_SRecord result_view;
    FVM_SResult result;
    if (!view || !used || !limit || limit > FVM_SRECORD_BODY_MAX)
    {
        return FVM_S_INVALID;
    }
    result = read_record((const unsigned char *)input, size, limit, 0, &record);
    if (result == FVM_S_OK)
    {
        result_view.tag = record.tag;
        result_view.payload = record.body;
        result_view.size = record.body_size;
        result_view.encoded_size = record.size;
        *view = result_view;
        *used = record.size;
    }
    return result;
}
