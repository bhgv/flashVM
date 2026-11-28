/* Copyright (c) 2026 bhgv
 * EN: Store the bounded field maps and declaration as one zlib stream in Dis.
 * RU: Хранение ограниченных карт полей и декларации одним потоком zlib в Dis.
 */
#include "dis_interface.h"
#include <stdlib.h>
#include <string.h>
#include <zlib.h>


/* EN: Decode a four-byte unsigned length in network order.
 * RU: Прочитать четырёхбайтовую беззнаковую длину в сетевом порядке. */
static uint32_t word(const unsigned char *bytes)
{
    return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
        ((uint32_t)bytes[2] << 8) | bytes[3];
}


/* EN: Store a bounded length in four bytes of caller storage.
 * RU: Записать ограниченную длину в четыре байта памяти вызывающего. */
static void put(unsigned char *bytes, size_t length)
{
    bytes[0] = length >> 24;
    bytes[1] = length >> 16;
    bytes[2] = length >> 8;
    bytes[3] = length;
}


/* EN: Check both expanded lengths before allocating.
 * RU: Проверить обе длины распакованных данных до выделения памяти. */
static int lengths(size_t fields, size_t info)
{
    return fields <= STYXRPC_DIS_NAMES_LIMIT && info <= STYXRPC_DIS_INFO_LIMIT &&
        (fields || info) && (!info || info >= STYXRPC_DIS_INFO_HEADER);
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_metadata_pack(StyxRpcDisBytes fields, StyxRpcDisBytes info, StyxRpcDisBytes *out)
{
    if (!out || !lengths(fields.size, info.size) || (fields.size && !fields.data) ||
        (info.size && !info.data))
    {
        return 0;
    }
    size_t total = fields.size + info.size;
    uLongf compressed = compressBound(total);
    unsigned char *plain = malloc(total);
    unsigned char *packed = malloc(STYXRPC_DIS_METADATA_HEADER + compressed);
    if (!plain || !packed)
    {
        free(plain);
        free(packed);
        return 0;
    }
    if (fields.size)
    {
        memcpy(plain, fields.data, fields.size);
    }
    if (info.size)
    {
        memcpy(plain + fields.size, info.data, info.size);
    }
    int result = compress2(packed + STYXRPC_DIS_METADATA_HEADER, &compressed, plain, total, Z_BEST_COMPRESSION);
    free(plain);
    if (result != Z_OK || compressed > STYXRPC_DIS_METADATA_LIMIT - STYXRPC_DIS_METADATA_HEADER)
    {
        free(packed);
        return 0;
    }
    put(packed, fields.size);
    put(packed + 4, info.size);
    *out = (StyxRpcDisBytes){packed, STYXRPC_DIS_METADATA_HEADER + compressed};
    return 1;
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_metadata_unpack(const void *data, size_t size, StyxRpcDisBytes *out, size_t *fields)
{
    if (!data || !out || !fields || size <= STYXRPC_DIS_METADATA_HEADER || size > STYXRPC_DIS_METADATA_LIMIT)
    {
        return 0;
    }
    const unsigned char *bytes = data;
    size_t field_size = word(bytes), info_size = word(bytes + 4);
    if (!lengths(field_size, info_size))
    {
        return 0;
    }
    size_t total = field_size + info_size;
    unsigned char *plain = malloc(total);
    if (!plain)
    {
        return 0;
    }
    z_stream stream = {0};
    stream.next_in = (Bytef *)bytes + STYXRPC_DIS_METADATA_HEADER;
    stream.avail_in = (uInt)(size - STYXRPC_DIS_METADATA_HEADER);
    stream.next_out = plain;
    stream.avail_out = (uInt)total;
    int valid = 0;
    if (inflateInit(&stream) == Z_OK)
    {
        valid = inflate(&stream, Z_FINISH) == Z_STREAM_END && stream.total_out == total && !stream.avail_in;
        inflateEnd(&stream);
    }
    if (!valid)
    {
        free(plain);
        return 0;
    }
    *out = (StyxRpcDisBytes){plain, total};
    *fields = field_size;
    return 1;
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_info_tail(const void *tail, size_t size, size_t *extent)
{
    if (!tail || size < STYXRPC_DIS_INFO_TAIL)
    {
        return 0;
    }
    const unsigned char *bytes = (const unsigned char *)tail + size - STYXRPC_DIS_INFO_TAIL;
    if (memcmp(bytes + 4, STYXRPC_DIS_INFO_FOOTER, STYXRPC_DIS_INFO_TAIL - 4))
    {
        return 0;
    }
    uint32_t length = word(bytes);
    if (length <= STYXRPC_DIS_METADATA_HEADER || length > STYXRPC_DIS_METADATA_LIMIT || !extent)
    {
        return -1;
    }
    *extent = length;
    return 1;
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_info_section(const void *data, size_t size, StyxRpcDisBytes *out)
{
    size_t fields;
    StyxRpcDisBytes plain;
    if (!out || !styxrpc_dis_metadata_unpack(data, size, &plain, &fields))
    {
        return 0;
    }
    size_t extent = plain.size - fields;
    unsigned char *storage = (unsigned char *)plain.data;
    StyxRpcDisInfo info;
    if (!extent || !styxrpc_dis_info_parse(storage + fields, extent, &info))
    {
        free(storage);
        if (!extent)
        {
            *out = (StyxRpcDisBytes){0};
        }
        return !extent;
    }
    memmove(storage, storage + fields, extent);
    *out = (StyxRpcDisBytes){storage, extent};
    return 1;
}


/* EN/RU: See dis_interface.h. / См. dis_interface.h. */
int styxrpc_dis_info_image(const void *image, size_t size, StyxRpcDisBytes *out)
{
    if (!out)
    {
        return -1;
    }
    size_t extent;
    int found = styxrpc_dis_info_tail(image, size, &extent);
    if (found <= 0)
    {
        if (!found)
        {
            *out = (StyxRpcDisBytes){0};
        }
        return found;
    }
    if (extent > size - STYXRPC_DIS_INFO_TAIL ||
        !styxrpc_dis_info_section((const unsigned char *)image + size - STYXRPC_DIS_INFO_TAIL - extent, extent, out))
    {
        return -1;
    }
    return out->size != 0;
}
