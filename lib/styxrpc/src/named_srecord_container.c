/* Copyright (c) 2026 bhgv
 * EN: Translate typed containers at the VM boundary, keeping full child records on the wire.
 * RU: Преобразовывать контейнеры на границе VM, передавая полные дочерние записи.
 */
#include "styxrpc/named_srecord.h"
#include "styxrpc/named_cell.h"
#include <stdlib.h>
#include <string.h>

#define CONTAINER_HEADER 2U /* Legacy tag and one-byte member/attachment count. */
#define FIELD_LENGTH 4U     /* Legacy UInt32 byte extent of each field. */
#define SELECTOR_PREFIX (1U + STYXRPC_CELL_TOKEN) /* Legacy tag and zero token. */


/* EN: Validate the original VM frame through the existing typed codecs.
 * RU: Проверить исходный кадр VM существующими типизированными кодеками. */
static int legacy_valid(const unsigned char *frame, size_t size)
{
    size_t count;
    if (size < CONTAINER_HEADER)
    {
        return 0;
    }
    if (frame[0] == STYXRPC_NAMED_VECTOR)
    {
        StyxRpcNamedField fields[STYXRPC_NAMED_VECTOR_SLOTS];
        return styxrpc_named_vector_read(frame, size, fields, STYXRPC_NAMED_VECTOR_SLOTS, &count);
    }
    if (frame[0] == STYXRPC_NAMED_STRUCTURED)
    {
        StyxRpcNamedField graph;
        StyxRpcNamedAttachment items[STYXRPC_NAMED_ATTACHMENTS];
        return styxrpc_named_structured_read(frame, size, &graph, items, STYXRPC_NAMED_ATTACHMENTS, &count);
    }
    return 0;
}


/* EN: Read the counted legacy field's four-byte length from a checked input.
 * RU: Прочитать четырёхбайтовую длину поля из проверенного входа. */
static size_t field_length(const unsigned char *bytes)
{
    size_t length = 0;
    for (unsigned i = 0; i < FIELD_LENGTH; ++i)
    {
        length = (length << 8) | bytes[i];
    }
    return length;
}


/* EN: Build adjacent checked child records in the provided bounded output.
 * RU: Собрать соседние дочерние записи с CRC в ограниченном буфере. */
static int pack_fields(const unsigned char *frame, size_t size, unsigned char *body, size_t capacity, size_t *used)
{
    size_t offset = 0;
    unsigned index = 0;
    for (size_t cursor = CONTAINER_HEADER; cursor < size; ++index)
    {
        size_t length = field_length(frame + cursor);
        cursor += FIELD_LENGTH;
        const unsigned char *field = frame + cursor;
        const int selector = frame[0] == STYXRPC_NAMED_STRUCTURED && (index & 1U);
        const size_t skip = selector ? SELECTOR_PREFIX : 1U;
        const unsigned tag = selector ? STYXRPC_SRECORD_PATH : field[0];
        size_t written;
        if (fvm_sunified_write(tag, field + skip, length - skip, body + offset,
            capacity - offset, &written) != FVM_S_OK)
        {
            return 0;
        }
        offset += written;
        cursor += length;
    }
    *used = offset;
    return 1;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
int styxrpc_named_srecord_pack_container(const void *input, size_t size, unsigned char **output, size_t *used)
{
    if (!input || !output || !used || !legacy_valid(input, size))
    {
        return 0;
    }
    const unsigned char *frame = input;
    const unsigned tag = frame[0] == STYXRPC_NAMED_VECTOR ? STYXRPC_SRECORD_VECTOR : STYXRPC_SRECORD_STRUCTURE;
    const size_t fields = frame[0] == STYXRPC_NAMED_VECTOR ? frame[1] : 1U + 2U * frame[1];
    const size_t bound = size + fields * FVM_SUNIFIED_OVERHEAD;
    const size_t capacity = bound < FVM_SRECORD_BODY_MAX ? bound : FVM_SRECORD_BODY_MAX;
    unsigned char *body = malloc(capacity);
    size_t body_size, wire_size;
    if (!body || !pack_fields(frame, size, body, capacity, &body_size) ||
        fvm_sunified_write(tag, body, body_size, NULL, 0, &wire_size) != FVM_S_OK ||
        wire_size > STYXRPC_NAMED_RECORD_MAX)
    {
        free(body);
        return 0;
    }
    unsigned char *wire = malloc(wire_size);
    const int ok = wire && fvm_sunified_write(tag, body, body_size, wire, wire_size, &wire_size) == FVM_S_OK;
    free(body);
    if (!ok)
    {
        free(wire);
        return 0;
    }
    *output = wire;
    *used = wire_size;
    return 1;
}


/* EN: Restore one old field prefix and the payload. A path restores a zero token.
 * RU: Восстановить старый префикс поля и тело. Для пути вернуть нулевой жетон. */
static void put_field(unsigned char *out, const FVM_SUnified *field, size_t prefix)
{
    size_t length = prefix + field->body_size;
    for (unsigned i = FIELD_LENGTH; i; --i)
    {
        out[i - 1U] = (unsigned char)length;
        length >>= 8;
    }
    out += FIELD_LENGTH;
    out[0] = field->tag == STYXRPC_SRECORD_PATH ? STYXRPC_NAMED_CELL_REF : (unsigned char)field->tag;
    memset(out + 1, 0, prefix - 1U);
    memcpy(out + prefix, field->body, field->body_size);
}


/* EN: Restore only the ordered fields of a grammar-checked container.
 * RU: Восстановить поля контейнера в порядке проверенной грамматики. */
static int unpack_fields(const FVM_SUnified *outer, unsigned char *frame, size_t capacity, size_t *used)
{
    unsigned count = 0;
    size_t offset = CONTAINER_HEADER;
    for (size_t cursor = 0; cursor < outer->body_size; ++count)
    {
        FVM_SUnified field;
        if (fvm_sunified_read(outer->body + cursor, outer->body_size - cursor,
            FVM_SRECORD_BODY_MAX, &field) != FVM_S_OK)
        {
            return 0;
        }
        const size_t prefix = field.tag == STYXRPC_SRECORD_PATH ? SELECTOR_PREFIX : 1U;
        const size_t room = capacity - offset;
        if (room < FIELD_LENGTH + prefix || field.body_size > room - FIELD_LENGTH - prefix)
        {
            return 0;
        }
        put_field(frame + offset, &field, prefix);
        offset += FIELD_LENGTH + prefix + field.body_size;
        cursor += field.size;
    }
    frame[0] = outer->tag == STYXRPC_SRECORD_VECTOR ? STYXRPC_NAMED_VECTOR : STYXRPC_NAMED_STRUCTURED;
    frame[1] = (unsigned char)(frame[0] == STYXRPC_NAMED_VECTOR ? count : (count - 1U) / 2U);
    *used = offset;
    return 1;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
int styxrpc_named_srecord_unpack_container(const void *input, size_t size, unsigned char **output, size_t *used)
{
    FVM_SUnified outer;
    if (!output || !used || !styxrpc_named_srecord_read(input, size, &outer) ||
        (outer.tag != STYXRPC_SRECORD_VECTOR && outer.tag != STYXRPC_SRECORD_STRUCTURE))
    {
        return 0;
    }
    const size_t extra = outer.tag == STYXRPC_SRECORD_VECTOR ? STYXRPC_NAMED_VECTOR_SLOTS * FIELD_LENGTH :
        STYXRPC_NAMED_ATTACHMENTS * (2U * FIELD_LENGTH + SELECTOR_PREFIX);
    const size_t bound = CONTAINER_HEADER + outer.body_size + extra;
    const size_t capacity = bound < STYXRPC_NAMED_TYPED_MAX ? bound : STYXRPC_NAMED_TYPED_MAX;
    unsigned char *frame = malloc(capacity);
    size_t length;
    if (!frame || !unpack_fields(&outer, frame, capacity, &length) || !legacy_valid(frame, length))
    {
        free(frame);
        return 0;
    }
    *output = frame;
    *used = length;
    return 1;
}
