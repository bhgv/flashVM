/* Copyright (c) 2026 bhgv
 * EN: Common admission for counted cell values.
 * RU: Общая проверка кадров значений с длиной для ячеек.
 */
#include "styxrpc/named_cell.h"
#include "named_value_wire.h"
#include <float.h>
#include <string.h>


/* EN: Validate the scalar type byte and body of a counted record field.
 * RU: Проверить байт типа и тело скалярного поля записи. */
static int scalar(const void *frame, size_t size)
{
    if (!frame || !size || size > STYXRPC_NAMED_RECORD_MAX)
    {
        return 0;
    }
    const unsigned char *bytes = frame;
    switch (bytes[0])
    {
    case STYXRPC_NAMED_NUMBER:
        return size == 1 + STYXRPC_NAMED_NUMBER_BYTES;
    case STYXRPC_NAMED_TEXT:
        return 1;
    case STYXRPC_NAMED_BOOLEAN:
        return size == 2 && bytes[1] <= 1;
    case STYXRPC_NAMED_NULL:
    case STYXRPC_NAMED_UNDEFINED:
        return size == 1;
    default:
        return 0;
    }
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
int styxrpc_cell_scalar(const void *frame, size_t size)
{
    return size <= STYXRPC_NAMED_MAX && scalar(frame, size);
}


#define CELL_GRAPH_HEADER 16U      /* FVMG envelope before the graph body. */
#define CELL_GRAPH_VERSION_OFFSET 7U /* Low byte of the version in the FVMG envelope. */
#define CELL_GRAPH_MIN_VERSION 1U    /* Earliest snapshot envelope recognized by FlashVM. */
#define CELL_GRAPH_MAX_VERSION 9U    /* Latest snapshot envelope recognized by FlashVM. */
#define CELL_GRAPH_SIZE_OFFSET 8U    /* Big-endian graph body size in the FVMG header. */
#define CELL_GRAPH_CRC_OFFSET 12U    /* Big-endian IEEE CRC-32 of the graph body. */
#define CELL_GRAPH_CRC_POLY UINT32_C(0xedb88320) /* Reflected IEEE CRC-32 polynomial. */


/* EN: Read a big-endian 32-bit field. bytes must point at four readable bytes.
 * RU: Прочитать 32-битное поле старшим байтом вперёд из четырёх доступных bytes. */
static uint32_t graph_word(const unsigned char *bytes)
{
    return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
        ((uint32_t)bytes[2] << 8) | bytes[3];
}


/* EN: Return the IEEE CRC-32 of the size borrowed bytes in the snapshot body.
 * RU: Вычислить IEEE CRC-32 тела снимка из size заимствованных байтов. */
static uint32_t graph_crc(const unsigned char *bytes, size_t size)
{
    uint32_t crc = UINT32_MAX;
    for (size_t i = 0; i < size; ++i)
    {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8; ++bit)
        {
            crc = (crc >> 1) ^ ((0U - (crc & 1U)) & CELL_GRAPH_CRC_POLY);
        }
    }
    return crc ^ UINT32_MAX;
}


/* EN: Validate the FVMG header, declared body size and checksum.
 * RU: Проверить заголовок FVMG, заявленную длину и контрольную сумму. */
static int graph_envelope(const unsigned char *bytes, size_t size)
{
    return size > CELL_GRAPH_HEADER && !memcmp(bytes, "FVMG\0\0\0", 7) &&
        bytes[CELL_GRAPH_VERSION_OFFSET] >= CELL_GRAPH_MIN_VERSION &&
        bytes[CELL_GRAPH_VERSION_OFFSET] <= CELL_GRAPH_MAX_VERSION &&
        graph_word(bytes + CELL_GRAPH_SIZE_OFFSET) == size - CELL_GRAPH_HEADER &&
        graph_word(bytes + CELL_GRAPH_CRC_OFFSET) == graph_crc(bytes + CELL_GRAPH_HEADER, size - CELL_GRAPH_HEADER);
}


/* EN/RU: See named_value_wire.h. / См. named_value_wire.h. */
int styxrpc_named_field_value(const void *frame, size_t size)
{
    if (scalar(frame, size))
    {
        return 1;
    }
    const unsigned char *bytes = frame;
    return bytes && size > 1 && size <= STYXRPC_NAMED_RECORD_MAX &&
        bytes[0] == STYXRPC_NAMED_VALUE && graph_envelope(bytes + 1, size - 1);
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
int styxrpc_cell_graph(const void *frame, size_t size, uint64_t *serial, StyxRpcNamedField *graph)
{
    const unsigned char *bytes = frame;
    if (!bytes || size <= STYXRPC_CELL_GRAPH_PREFIX || size > STYXRPC_NAMED_MAX ||
        bytes[0] != STYXRPC_NAMED_AUTHORED_GRAPH)
    {
        return 0;
    }
    uint64_t marker = 0;
    for (size_t i = 1; i < STYXRPC_CELL_GRAPH_PREFIX; ++i)
    {
        marker = (marker << 8) | bytes[i];
    }
    const StyxRpcNamedField payload = {bytes + STYXRPC_CELL_GRAPH_PREFIX, size - STYXRPC_CELL_GRAPH_PREFIX};
    if (!marker || !graph_envelope(payload.bytes, payload.size))
    {
        return 0;
    }
    if (serial)
    {
        *serial = marker;
    }
    if (graph)
    {
        *graph = payload;
    }
    return 1;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
int styxrpc_cell_value(const void *frame, size_t size)
{
    return size <= STYXRPC_NAMED_MAX &&
        (styxrpc_named_field_value(frame, size) || styxrpc_cell_graph(frame, size, NULL, NULL));
}


/* EN: Match an already normalized signed or unsigned Int32 in a readable binary64 frame.
 * RU: Сверить уже приведённый знаковый или беззнаковый Int32 в доступном кадре binary64. */
static int integer_frame(const unsigned char *bytes, unsigned type)
{
    uint64_t bits = 0;
    for (size_t i = 0; i < STYXRPC_NAMED_NUMBER_BYTES; ++i)
    {
        bits = (bits << 8) | bytes[i];
    }
    double value;
    if (sizeof(value) != sizeof(bits) || FLT_RADIX != 2 || DBL_MANT_DIG != 53 ||
        bits == UINT64_C(0x8000000000000000))
    {
        return 0;
    }
    memcpy(&value, &bits, sizeof(value));
    if (type == STYXRPC_CELL_INT32)
    {
        return value >= INT32_MIN && value <= INT32_MAX && value == (int32_t)value;
    }
    return value >= 0 && value <= UINT32_MAX && value == (uint32_t)value;
}


/* EN/RU: See named_value_wire.h. / См. named_value_wire.h. */
int styxrpc_cell_accepts(unsigned type, const void *frame, size_t size)
{
    if (type == STYXRPC_CELL_ANY)
    {
        return size <= STYXRPC_NAMED_MAX && styxrpc_named_field_value(frame, size);
    }
    if (type == STYXRPC_CELL_AUTHORED_GRAPH)
    {
        return (frame && size == 1 && *(const unsigned char *)frame == STYXRPC_NAMED_NULL) ||
            styxrpc_cell_graph(frame, size, NULL, NULL);
    }
    if (!styxrpc_cell_scalar(frame, size))
    {
        return 0;
    }
    const unsigned char *bytes = frame;
    switch (type)
    {
    case STYXRPC_CELL_BOOLEAN:
        return bytes[0] == STYXRPC_NAMED_BOOLEAN;
    case STYXRPC_CELL_NUMBER:
        return bytes[0] == STYXRPC_NAMED_NUMBER;
    case STYXRPC_CELL_INT32:
    case STYXRPC_CELL_UINT32:
        return bytes[0] == STYXRPC_NAMED_NUMBER && integer_frame(bytes + 1, type);
    case STYXRPC_CELL_STRING:
        return bytes[0] == STYXRPC_NAMED_TEXT || bytes[0] == STYXRPC_NAMED_NULL;
    case STYXRPC_CELL_AUTHORED:
    {
        if (bytes[0] == STYXRPC_NAMED_NULL)
        {
            return 1;
        }
        if (bytes[0] != STYXRPC_NAMED_TEXT || size != STYXRPC_CELL_AUTHORED_MARKER)
        {
            return 0;
        }
        int nonzero = 0;
        for (size_t i = 1; i < size; ++i)
        {
            const unsigned char digit = bytes[i];
            if ((digit < '0' || digit > '9') && (digit < 'a' || digit > 'f'))
            {
                return 0;
            }
            if (digit != '0')
            {
                nonzero = 1;
            }
        }
        return nonzero;
    }
    default:
        return 0;
    }
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
int styxrpc_named_cell_path_read(const void *frame, size_t size,
    StyxRpcCellPathKey *keys, size_t capacity, size_t *count)
{
    const unsigned char *bytes = frame;
    size_t at = 1 + STYXRPC_CELL_TOKEN;
    if (!bytes || size < at || size > STYXRPC_NAMED_MAX || !count || bytes[0] != STYXRPC_NAMED_CELL_REF)
    {
        return 0;
    }
    if (size == at)
    {
        *count = 0;
        return 1;
    }
    size_t used = bytes[at++];
    const int typed = used == 0;
    if (typed && at < size)
    {
        used = bytes[at++];
    }
    if (!used || used > STYXRPC_CELL_PATH_KEYS || (keys && used > capacity))
    {
        return 0;
    }
    StyxRpcCellPathKey staged[STYXRPC_CELL_PATH_KEYS] = {0};
    for (size_t i = 0; i < used; ++i)
    {
        if (at == size)
        {
            return 0;
        }
        unsigned kind = typed ? bytes[at++] : STYXRPC_CELL_PATH_LEGACY;
        staged[i].kind = kind;
        if (kind == STYXRPC_CELL_PATH_INDEX)
        {
            if (size - at < 4 || graph_word(bytes + at) > STYXRPC_CELL_PATH_INDEX_MAX)
            {
                return 0;
            }
            staged[i].index = graph_word(bytes + at);
            at += 4;
            continue;
        }
        if (kind > STYXRPC_CELL_PATH_LEGACY || size - at < 2)
        {
            return 0;
        }
        size_t length = ((size_t)bytes[at] << 8) | bytes[at + 1];
        at += 2;
        if (length > size - at)
        {
            return 0;
        }
        staged[i].name = (StyxRpcNamedField){bytes + at, length};
        at += length;
    }
    if (at != size)
    {
        return 0;
    }
    if (keys)
    {
        memcpy(keys, staged, used * sizeof(*keys));
    }
    *count = used;
    return 1;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
int styxrpc_named_cell_path_write(const void *token, const StyxRpcCellPathKey *keys,
    size_t count, void *frame, size_t capacity, size_t *size)
{
    if (!token || (count && !keys) || count > STYXRPC_CELL_PATH_KEYS || (!frame && capacity) || !size)
    {
        return 0;
    }
    size_t total = 1 + STYXRPC_CELL_TOKEN + (count != 0);
    int typed = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const StyxRpcCellPathKey *key = keys + i;
        size_t length = 2; /* An index record has four payload bytes. */
        if (key->kind == STYXRPC_CELL_PATH_INDEX)
        {
            if (key->index > STYXRPC_CELL_PATH_INDEX_MAX)
            {
                return 0;
            }
        }
        else
        {
            length = key->name.size;
            if (key->kind > STYXRPC_CELL_PATH_LEGACY || (length && !key->name.bytes) ||
                length > STYXRPC_CELL_PATH_KEY_MAX)
            {
                return 0;
            }
        }
        typed |= key->kind != STYXRPC_CELL_PATH_LEGACY;
        total += 2 + length;
    }
    total += typed ? 1 + count : 0;
    if (total > STYXRPC_NAMED_MAX || (frame && total > capacity))
    {
        return 0;
    }
    if (!frame)
    {
        *size = total;
        return 1;
    }
    unsigned char *bytes = frame;
    bytes[0] = STYXRPC_NAMED_CELL_REF;
    memcpy(bytes + 1, token, STYXRPC_CELL_TOKEN);
    size_t at = 1 + STYXRPC_CELL_TOKEN;
    if (typed)
    {
        bytes[at++] = 0;
    }
    if (count)
    {
        bytes[at++] = (unsigned char)count;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const StyxRpcCellPathKey *key = keys + i;
        if (typed)
        {
            bytes[at++] = (unsigned char)key->kind;
        }
        if (key->kind == STYXRPC_CELL_PATH_INDEX)
        {
            for (unsigned shift = 32; shift; shift -= 8)
            {
                bytes[at++] = (unsigned char)(key->index >> (shift - 8));
            }
            continue;
        }
        size_t length = key->name.size;
        bytes[at++] = (unsigned char)(length >> 8);
        bytes[at++] = (unsigned char)length;
        if (length)
        {
            memcpy(bytes + at, key->name.bytes, length);
            at += length;
        }
    }
    *size = total;
    return 1;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
int styxrpc_named_cell_ref_read(const void *frame, size_t size,
    StyxRpcNamedField *keys, size_t capacity, size_t *count)
{
    const unsigned char *bytes = frame;
    size_t root = 1 + STYXRPC_CELL_TOKEN;
    StyxRpcCellPathKey parsed[STYXRPC_CELL_PATH_KEYS];
    size_t used;
    if (!count || (bytes && size > root && !bytes[root]) ||
        !styxrpc_named_cell_path_read(bytes, size, parsed, STYXRPC_CELL_PATH_KEYS, &used) ||
        (keys && used > capacity))
    {
        return 0;
    }
    if (keys)
    {
        for (size_t i = 0; i < used; ++i)
        {
            keys[i] = parsed[i].name;
        }
    }
    *count = used;
    return 1;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
int styxrpc_named_cell_ref_write(const void *token, const StyxRpcNamedField *keys,
    size_t count, void *frame, size_t capacity, size_t *size)
{
    if (count > STYXRPC_CELL_PATH_KEYS || (count && !keys) || !frame)
    {
        return 0;
    }
    StyxRpcCellPathKey path[STYXRPC_CELL_PATH_KEYS];
    for (size_t i = 0; i < count; ++i)
    {
        path[i] = (StyxRpcCellPathKey){STYXRPC_CELL_PATH_LEGACY, 0, keys[i]};
    }
    return styxrpc_named_cell_path_write(token, path, count, frame, capacity, size);
}


/* EN: Accept one complete scalar, snapshot, or cell descriptor as a vector field.
 * RU: Проверить скаляр, снимок или дескриптор ячейки как поле вектора. */
static int vector_field(const unsigned char *bytes, size_t size)
{
    size_t count;
    return bytes && size && (bytes[0] == STYXRPC_NAMED_CELL_REF ?
        styxrpc_named_cell_path_read(bytes, size, NULL, 0, &count) : styxrpc_named_field_value(bytes, size));
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
int styxrpc_named_vector_read(const void *frame, size_t size,
    StyxRpcNamedField *fields, size_t capacity, size_t *count)
{
    const unsigned char *bytes = frame;
    if (!bytes || size < STYXRPC_NAMED_VECTOR_HEADER || size > STYXRPC_NAMED_TYPED_MAX ||
        bytes[0] != STYXRPC_NAMED_VECTOR || !bytes[1] ||
        bytes[1] > STYXRPC_NAMED_VECTOR_SLOTS || bytes[1] > capacity || !fields || !count)
    {
        return 0;
    }
    StyxRpcNamedField staged[STYXRPC_NAMED_VECTOR_SLOTS];
    size_t offset = STYXRPC_NAMED_VECTOR_HEADER;
    for (size_t i = 0; i < bytes[1]; ++i)
    {
        if (size - offset < STYXRPC_NAMED_VECTOR_LENGTH)
        {
            return 0;
        }
        size_t length = graph_word(bytes + offset);
        offset += STYXRPC_NAMED_VECTOR_LENGTH;
        if (length > size - offset || !vector_field(bytes + offset, length))
        {
            return 0;
        }
        staged[i].bytes = bytes + offset;
        staged[i].size = length;
        offset += length;
    }
    if (offset != size)
    {
        return 0;
    }
    memcpy(fields, staged, bytes[1] * sizeof(*fields));
    *count = bytes[1];
    return 1;
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
int styxrpc_named_vector_write(const StyxRpcNamedField *fields, size_t count,
    void *frame, size_t capacity, size_t *size)
{
    unsigned char *bytes = frame;
    size_t total = STYXRPC_NAMED_VECTOR_HEADER;
    if (!fields || !count || count > STYXRPC_NAMED_VECTOR_SLOTS || !bytes || !size)
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (total > STYXRPC_NAMED_TYPED_MAX - STYXRPC_NAMED_VECTOR_LENGTH ||
            fields[i].size > STYXRPC_NAMED_TYPED_MAX - STYXRPC_NAMED_VECTOR_LENGTH - total ||
            !vector_field(fields[i].bytes, fields[i].size))
        {
            return 0;
        }
        total += STYXRPC_NAMED_VECTOR_LENGTH + fields[i].size;
    }
    if (total > capacity)
    {
        return 0;
    }
    bytes[0] = STYXRPC_NAMED_VECTOR;
    bytes[1] = (unsigned char)count;
    size_t offset = STYXRPC_NAMED_VECTOR_HEADER;
    for (size_t i = 0; i < count; ++i)
    {
        size_t length = fields[i].size;
        for (size_t j = STYXRPC_NAMED_VECTOR_LENGTH; j; --j)
        {
            bytes[offset + j - 1] = (unsigned char)length;
            length >>= 8;
        }
        offset += STYXRPC_NAMED_VECTOR_LENGTH;
        memcpy(bytes + offset, fields[i].bytes, fields[i].size);
        offset += fields[i].size;
    }
    *size = total;
    return 1;
}
