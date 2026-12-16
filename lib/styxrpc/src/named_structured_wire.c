/* Copyright (c) 2026 bhgv
 * EN: Validate and marshal graph snapshots with explicit live member slots.
 * RU: Проверять и передавать снимки графов с явно указанными живыми слотами.
 */
#include "styxrpc/named_cell.h"
#include "styxrpc/module_ref.h"
#include "named_value_wire.h"
#include <string.h>

#define STRUCTURED_HEADER 2U /* Tag followed by the attachment count. */
#define STRUCTURED_LENGTH 4U /* Big-endian length before each complete record. */


/* EN: Consume one length and borrowed subrecord from a complete byte span.
 * RU: Выбрать одну длину и заимствованную подзапись из полного диапазона байтов. */
static int next(const unsigned char **cursor, size_t *left, StyxRpcNamedField *out)
{
    if (*left <= STRUCTURED_LENGTH)
    {
        return 0;
    }
    size_t count = 0;
    for (size_t i = 0; i < STRUCTURED_LENGTH; ++i)
    {
        count = (count << 8) | (*cursor)[i];
    }
    if (!count || count > *left - STRUCTURED_LENGTH)
    {
        return 0;
    }
    out->bytes = *cursor + STRUCTURED_LENGTH;
    out->size = count;
    *cursor += STRUCTURED_LENGTH + count;
    *left -= STRUCTURED_LENGTH + count;
    return 1;
}


/* EN: Validate exact descriptor syntax against the scope included in its frame.
 * Actual authority is checked by the importing side against its connection.
 * RU: Проверить синтаксис дескриптора по содержащейся в кадре области.
 * Права проверяет получатель по своему подключению. */
static int module_frame(const StyxRpcNamedField *field)
{
    if (!field->bytes || field->size <= 1 + STYXRPC_MODULE_REF_HEADER ||
        field->bytes[0] != STYXRPC_NAMED_MODULE_REF)
    {
        return 0;
    }
    const unsigned char *payload = field->bytes + 1;
    const unsigned char *scope = payload + STYXRPC_MODULE_REF_HEADER - STYXRPC_MODULE_REF_SCOPE_SIZE;
    StyxRpcModuleRef exact;
    return styxrpc_module_ref_decode(payload, field->size - 1, scope, &exact);
}


/* EN: Check a typed location and one exact reference. The receiver checks pair scope.
 * RU: Проверить типизированный путь и точную ссылку. Область пары проверяет получатель. */
static int valid_attachment(const StyxRpcNamedAttachment *item)
{
    static const unsigned char empty[STYXRPC_CELL_TOKEN] = {0}; /* Selectors do not grant a lease. */
    const StyxRpcNamedField *path = &item->path;
    const StyxRpcNamedField *reference = &item->reference;
    StyxRpcCellPathKey keys[STYXRPC_CELL_PATH_KEYS];
    size_t count;
    if (!path->bytes || path->size <= 1 + STYXRPC_CELL_TOKEN ||
        memcmp(path->bytes + 1, empty, sizeof(empty)) || path->bytes[1 + STYXRPC_CELL_TOKEN] ||
        !styxrpc_named_cell_path_read(path->bytes, path->size, keys, STYXRPC_CELL_PATH_KEYS, &count) || !count ||
        !reference->bytes || !reference->size)
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (keys[i].kind == STYXRPC_CELL_PATH_LEGACY)
        {
            return 0;
        }
    }
    if (reference->bytes[0] == STYXRPC_NAMED_CELL_REF)
    {
        return styxrpc_named_cell_path_read(reference->bytes, reference->size, NULL, 0, &count);
    }
    return module_frame(reference);
}


/* EN: Require a valid tagged FVMG envelope. The destination VM validates its objects.
 * RU: Потребовать корректную оболочку FVMG. Объекты проверяет целевая VM. */
static int valid_graph(const StyxRpcNamedField *snapshot)
{
    return snapshot && snapshot->size && snapshot->bytes && snapshot->bytes[0] == STYXRPC_NAMED_VALUE &&
        styxrpc_named_field_value(snapshot->bytes, snapshot->size);
}


/* EN/RU: See styxrpc/named_cell.h. / См. styxrpc/named_cell.h. */
int styxrpc_named_structured_read(const void *frame, size_t size, StyxRpcNamedField *snapshot,
    StyxRpcNamedAttachment *attachments, size_t capacity, size_t *count)
{
    const unsigned char *bytes = frame;
    if (!bytes || size <= STRUCTURED_HEADER || size > STYXRPC_NAMED_TYPED_MAX || !snapshot || !attachments || !count ||
        bytes[0] != STYXRPC_NAMED_STRUCTURED || !bytes[1] || bytes[1] > STYXRPC_NAMED_ATTACHMENTS ||
        bytes[1] > capacity)
    {
        return 0;
    }
    size_t length = bytes[1];
    size_t left = size - STRUCTURED_HEADER;
    const unsigned char *cursor = bytes + STRUCTURED_HEADER;
    StyxRpcNamedField graph;
    StyxRpcNamedAttachment staged[STYXRPC_NAMED_ATTACHMENTS];
    if (!next(&cursor, &left, &graph) || !valid_graph(&graph))
    {
        return 0;
    }
    for (size_t i = 0; i < length; ++i)
    {
        StyxRpcNamedAttachment *item = staged + i;
        if (!next(&cursor, &left, &item->path) || !next(&cursor, &left, &item->reference) || !valid_attachment(item))
        {
            return 0;
        }
    }
    if (left)
    {
        return 0;
    }
    *snapshot = graph;
    *count = length;
    memcpy(attachments, staged, length * sizeof(*staged));
    return 1;
}


/* EN: Accumulate one validated record's encoded size without wrapping.
 * RU: Прибавить размер кодирования проверенной записи без переполнения. */
static int account(size_t *total, size_t size)
{
    if (STYXRPC_NAMED_TYPED_MAX - *total < STRUCTURED_LENGTH ||
        size > STYXRPC_NAMED_TYPED_MAX - *total - STRUCTURED_LENGTH)
    {
        return 0;
    }
    *total += STRUCTURED_LENGTH + size;
    return 1;
}


/* EN: Copy one measured record to dst and return the next output byte.
 * RU: Скопировать измеренную запись в dst и выдать следующий байт вывода. */
static unsigned char *append(unsigned char *dst, const StyxRpcNamedField *field)
{
    size_t size = field->size;
    for (size_t i = STRUCTURED_LENGTH; i; --i)
    {
        dst[i - 1] = (unsigned char)size;
        size >>= 8;
    }
    memcpy(dst + STRUCTURED_LENGTH, field->bytes, field->size);
    return dst + STRUCTURED_LENGTH + field->size;
}


/* EN/RU: See styxrpc/named_cell.h. / См. styxrpc/named_cell.h. */
int styxrpc_named_structured_write(const StyxRpcNamedField *snapshot, const StyxRpcNamedAttachment *attachments,
    size_t count, void *frame, size_t capacity, size_t *size)
{
    size_t total = STRUCTURED_HEADER;
    if (!count || count > STYXRPC_NAMED_ATTACHMENTS || !attachments || !size || (!frame && capacity) ||
        !valid_graph(snapshot) || !account(&total, snapshot->size))
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const StyxRpcNamedAttachment *item = attachments + i;
        if (!valid_attachment(item) || !account(&total, item->path.size) || !account(&total, item->reference.size))
        {
            return 0;
        }
    }
    if (frame)
    {
        if (total > capacity)
        {
            return 0;
        }
        unsigned char *bytes = frame;
        bytes[0] = STYXRPC_NAMED_STRUCTURED;
        bytes[1] = (unsigned char)count;
        unsigned char *cursor = append(bytes + STRUCTURED_HEADER, snapshot);
        for (size_t i = 0; i < count; ++i)
        {
            cursor = append(append(cursor, &attachments[i].path), &attachments[i].reference);
        }
    }
    *size = total;
    return 1;
}

/* EN/RU: See styxrpc/named_cell.h. / См. styxrpc/named_cell.h. */
int styxrpc_named_carrier_value(const void *frame, size_t size)
{
    if (!frame || !size || size > STYXRPC_NAMED_CARRIER_MAX)
    {
        return 0;
    }
    const StyxRpcNamedField direct = {frame, size};
    if (styxrpc_cell_accepts(STYXRPC_CELL_ANY, frame, size) || module_frame(&direct))
    {
        return 1;
    }
    StyxRpcNamedField snapshot;
    StyxRpcNamedAttachment items[STYXRPC_NAMED_ATTACHMENTS];
    size_t count;
    if (!styxrpc_named_structured_read(frame, size, &snapshot, items, STYXRPC_NAMED_ATTACHMENTS, &count))
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (!module_frame(&items[i].reference))
        {
            return 0;
        }
    }
    return 1;
}
