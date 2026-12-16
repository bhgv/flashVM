/* Copyright (c) 2026 bhgv
 * EN: Hold value frames behind live, session-local cell capabilities.
 * RU: Хранить кадры значений за живыми полномочиями ячеек сессии.
 */
#include "named_cell_store.h"
#include "named_value_wire.h"
#include <stdlib.h>
#include <string.h>

/* EN: Own one complete graph accepted from a creator fid.
 * RU: Владеть одним полным графом, принятым от fid создателя. */
typedef struct ApprovedGraph
{
    unsigned char *frame; /* Owned full frame, NULL if empty. */
    size_t size;          /* Length of frame. */
} ApprovedGraph;


struct NamedCell
{
    NamedCell *next; /* Link in the registry of live cells. */
    size_t refs; /* Leases plus queued transfers. */
    uint64_t revision; /* Monotonic within this cell lease. */
    size_t size; /* Count of bytes in the owned frame. */
    unsigned type; /* Admission policy fixed at creation. */
    unsigned char *frame; /* Current complete value frame. */
    ApprovedGraph approved[2]; /* Latest and previous creator snapshots. */
    ApprovedGraph offer;       /* Offered revision and detached graph, if any. */
    int creator_live;          /* The graph's creating fid is still open. */
    unsigned char token[STYXRPC_CELL_TOKEN]; /* Exact identity until final release. */
};


/* EN: Retain the newest graph, retiring the oldest only after allocation.
 * The current frame and revision remain untouched on failure.
 * RU: Удержать новый граф, снимая старый лишь после выделения буфера.
 * При ошибке текущие кадр и ревизия сохраняются. */
static int approve_graph(NamedCell *cell, const unsigned char *frame, size_t size)
{
    unsigned char *copy = malloc(size);
    if (!copy)
    {
        return 0;
    }
    memcpy(copy, frame, size);
    free(cell->approved[1].frame);
    cell->approved[1] = cell->approved[0];
    cell->approved[0] = (ApprovedGraph){copy, size};
    return 1;
}


/* EN: Read the validated, fixed-width network serial of a graph frame.
 * RU: Прочитать проверенный сетевой порядковый номер кадра графа. */
static uint64_t graph_serial(const unsigned char *frame)
{
    uint64_t serial = 0;
    for (size_t i = 1; i < STYXRPC_CELL_GRAPH_PREFIX; ++i)
    {
        serial = (serial << 8) | frame[i];
    }
    return serial;
}


/* EN/RU: See named_cell_store.h. / См. named_cell_store.h. */
NamedCell *styxrpc_cells_create(NamedCells *cells, const unsigned char *nonce,
    const void *frame, size_t size, unsigned type, unsigned char *token)
{
    if (cells->latest == UINT64_MAX)
    {
        return NULL;
    }
    NamedCell *cell = calloc(1, sizeof(*cell));
    unsigned char *copy = malloc(size);
    if (!cell || !copy || (type == STYXRPC_CELL_AUTHORED_GRAPH &&
        *(const unsigned char *)frame == STYXRPC_NAMED_AUTHORED_GRAPH && !approve_graph(cell, frame, size)))
    {
        free(cell);
        free(copy);
        return NULL;
    }
    memcpy(copy, frame, size);
    memcpy(token, nonce, STYXRPC_CELL_NONCE);
    uint64_t serial = ++cells->latest;
    for (size_t i = STYXRPC_CELL_TOKEN; i > STYXRPC_CELL_NONCE; --i)
    {
        token[i - 1] = (unsigned char)serial;
        serial >>= 8;
    }
    memcpy(cell->token, token, STYXRPC_CELL_TOKEN);
    cell->revision = 1;
    cell->frame = copy;
    cell->size = size;
    cell->type = type;
    cell->creator_live = type == STYXRPC_CELL_AUTHORED_GRAPH;
    cell->refs = 1;
    cell->next = cells->head;
    cells->head = cell;
    return cell;
}


/* EN/RU: See named_cell_store.h. / См. named_cell_store.h. */
NamedCell *styxrpc_cells_attach(NamedCells *cells, const unsigned char *token)
{
    for (NamedCell *cell = cells->head; cell; cell = cell->next)
    {
        if (cell->refs < SIZE_MAX && !memcmp(token, cell->token, STYXRPC_CELL_TOKEN))
        {
            ++cell->refs;
            return cell;
        }
    }
    return NULL;
}


/* EN/RU: See named_cell_store.h. / См. named_cell_store.h. */
void styxrpc_cells_release(NamedCells *cells, NamedCell *cell)
{
    if (cell && !--cell->refs)
    {
        NamedCell **link = &cells->head;
        while (*link != cell)
        {
            link = &(*link)->next;
        }
        *link = cell->next;
        free(cell->approved[0].frame);
        free(cell->approved[1].frame);
        free(cell->offer.frame);
        free(cell->frame);
        free(cell);
    }
}


/* EN: Discard the pending offer after a replacement or issuer retirement.
 * RU: Сбросить ожидающее предложение после замены или закрытия fid создателя. */
static void discard_offer(NamedCell *cell)
{
    free(cell->offer.frame);
    cell->offer = (ApprovedGraph){0};
}


/* EN/RU: See named_cell_store.h. / См. named_cell_store.h. */
void styxrpc_cells_retire_creator(NamedCell *cell)
{
    cell->creator_live = 0;
    discard_offer(cell);
}


/* EN: Parse a big-endian revision from a validated eight-byte prefix.
 * RU: Разобрать сетевую ревизию из проверенного восьмибайтного префикса. */
static uint64_t read_revision(const unsigned char *prefix)
{
    uint64_t revision = 0;
    for (size_t i = 0; i < STYXRPC_CELL_REVISION; ++i)
    {
        revision = (revision << 8) | prefix[i];
    }
    return revision;
}


/* EN: Copy cell's current frame to an owned buffer of *size bytes.
 * RU: Скопировать текущий кадр cell в собственный буфер из *size байт. */
static unsigned char *copy_value(const NamedCell *cell, size_t *size)
{
    unsigned char *copy = malloc(cell->size);
    if (copy)
    {
        memcpy(copy, cell->frame, cell->size);
        *size = cell->size;
    }
    return copy;
}


/* EN: Replace cell's frame, consuming the size-byte buffer on success only.
 * RU: Заменить кадр cell, приняв буфер из size байт только при успехе. */
static int replace_value(NamedCell *cell, int creator, unsigned char *frame, size_t size)
{
    if (cell->revision == UINT64_MAX || (creator && cell->type == STYXRPC_CELL_AUTHORED_GRAPH &&
        frame[0] == STYXRPC_NAMED_AUTHORED_GRAPH && !approve_graph(cell, frame, size)))
    {
        return 0;
    }
    free(cell->frame);
    cell->frame = frame;
    cell->size = size;
    ++cell->revision;
    discard_offer(cell);
    return 1;
}


/* EN: Copy cell's revision and value to an owned buffer of *size bytes.
 * RU: Скопировать ревизию и значение cell в собственный буфер из *size байт. */
static unsigned char *sample_value(const NamedCell *cell, size_t *size)
{
    size_t total = STYXRPC_CELL_REVISION + cell->size;
    unsigned char *copy = malloc(total);
    if (copy)
    {
        uint64_t revision = cell->revision;
        for (size_t i = STYXRPC_CELL_REVISION; i; --i)
        {
            copy[i - 1] = (unsigned char)revision;
            revision >>= 8;
        }
        memcpy(copy + STYXRPC_CELL_REVISION, cell->frame, cell->size);
        *size = total;
    }
    return copy;
}


/* EN: Check the fixed cell type and the exact graphs authorized to be installed.
 * RU: Проверить неизменный тип ячейки и точные графы, разрешённые для записи. */
static int accepts_write(const NamedCell *cell, int creator, const unsigned char *frame, size_t size)
{
    if (!styxrpc_cell_accepts(cell->type, frame, size))
    {
        return 0;
    }
    if (cell->type == STYXRPC_CELL_AUTHORED)
    {
        return creator || frame[0] == STYXRPC_NAMED_NULL;
    }
    if (cell->type != STYXRPC_CELL_AUTHORED_GRAPH || frame[0] == STYXRPC_NAMED_NULL)
    {
        return 1;
    }
    if (creator)
    {
        return !cell->approved[0].frame || graph_serial(frame) > graph_serial(cell->approved[0].frame);
    }
    for (size_t i = 0; i < 2; ++i)
    {
        if (cell->approved[i].size == size && !memcmp(cell->approved[i].frame, frame, size))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Compare the revision in request and commit its value on match. Borrow
 * size bytes. Consume request on commit (1). 0 means conflict, -1 rejection.
 * RU: Сравнить ревизию из request и записать значение при совпадении.
 * Заимствовать size байт. Поглотить request при записи (1). 0 означает
 * конфликт, -1 означает отказ. */
static int commit_value(NamedCell *cell, int creator, unsigned char *request, size_t size)
{
    size_t length = size - STYXRPC_CELL_REVISION;
    if (!accepts_write(cell, creator, request + STYXRPC_CELL_REVISION, length))
    {
        return -1;
    }
    const uint64_t expected = read_revision(request);
    if (!expected || cell->revision == UINT64_MAX)
    {
        return -1;
    }
    if (expected != cell->revision)
    {
        return 0;
    }
    memmove(request, request + STYXRPC_CELL_REVISION, length);
    return replace_value(cell, creator, request, length) ? 1 : -1;
}


/* EN: Stage one detached graph for the exact revision and preserve visible data.
 * Consume request only if the graph is queued. A reply is reserved before mutation.
 * RU: Поставить отделённый граф для точной ревизии без изменения видимых данных.
 * Забрать request при постановке. Буфер ответа выделяется до изменения. */
static int offer_value(NamedCell *cell, unsigned char **request, size_t size,
    unsigned char **reply, size_t *reply_size)
{
    const unsigned char *frame = *request + STYXRPC_CELL_REVISION;
    const uint64_t revision = read_revision(*request);
    if (!revision || frame[0] != STYXRPC_NAMED_VALUE ||
        !styxrpc_named_field_value(frame, size - STYXRPC_CELL_REVISION))
    {
        return 0;
    }
    unsigned char *status = malloc(1);
    if (!status)
    {
        return 0;
    }
    const int queued = revision == cell->revision && cell->revision < UINT64_MAX &&
        cell->creator_live && !cell->offer.frame;
    if (queued)
    {
        cell->offer = (ApprovedGraph){*request, size};
        *request = NULL;
    }
    status[0] = (unsigned char)queued;
    *reply = status;
    *reply_size = 1;
    return 1;
}


/* EN: Move the pending offer into a creator's reply. Null marks an empty queue.
 * RU: Передать предложение в ответ создателя. Null означает пустую очередь. */
static int recv_offer(NamedCell *cell, unsigned char **reply, size_t *reply_size)
{
    if (cell->offer.frame)
    {
        *reply = cell->offer.frame;
        *reply_size = cell->offer.size;
        cell->offer = (ApprovedGraph){0};
        return 1;
    }
    unsigned char *empty = malloc(1);
    if (!empty)
    {
        return 0;
    }
    *empty = STYXRPC_NAMED_NULL;
    *reply = empty;
    *reply_size = 1;
    return 1;
}


/* EN/RU: See named_cell_store.h. / См. named_cell_store.h. */
int styxrpc_cells_execute(NamedCell *cell, int creator, unsigned operation, unsigned char **request,
    size_t length, unsigned char **reply, size_t *reply_size)
{
    switch (operation)
    {
    case STYXRPC_CELL_GET:
        *reply = copy_value(cell, reply_size);
        return *reply != NULL;
    case STYXRPC_CELL_SAMPLE:
        *reply = sample_value(cell, reply_size);
        return *reply != NULL;
    case STYXRPC_CELL_OFFER:
        return !creator && cell->type == STYXRPC_CELL_AUTHORED_GRAPH &&
            offer_value(cell, request, length, reply, reply_size);
    case STYXRPC_CELL_RECV_OFFER:
        return creator && cell->type == STYXRPC_CELL_AUTHORED_GRAPH && recv_offer(cell, reply, reply_size);
    case STYXRPC_CELL_SET:
        if (accepts_write(cell, creator, *request, length) && replace_value(cell, creator, *request, length))
        {
            *request = NULL;
            return 1;
        }
        return 0;
    case STYXRPC_CELL_COMMIT:
    {
        unsigned char *status = malloc(1);
        if (!status)
        {
            return 0;
        }
        int result = commit_value(cell, creator, *request, length);
        if (result < 0)
        {
            free(status);
            return 0;
        }
        if (result)
        {
            *request = NULL;
        }
        status[0] = (unsigned char)result;
        *reply = status;
        *reply_size = 1;
        return 1;
    }
    default:
        return 0;
    }
}


/* EN/RU: See named_cell_store.h. / См. named_cell_store.h. */
void styxrpc_cells_unpin(NamedCells *cells, NamedCellPins *pins)
{
    for (size_t i = 0; i < pins->count; ++i)
    {
        styxrpc_cells_release(cells, pins->items[i]);
    }
    free(pins->items);
    *pins = (NamedCellPins){0};
}


/* EN/RU: See named_cell_store.h. / См. named_cell_store.h. */
int styxrpc_cells_pin_frame(NamedCells *cells, const unsigned char *frame, size_t size, NamedCellPins *pins)
{
    StyxRpcNamedField fields[STYXRPC_NAMED_VECTOR_SLOTS > STYXRPC_NAMED_ATTACHMENTS ?
        STYXRPC_NAMED_VECTOR_SLOTS : STYXRPC_NAMED_ATTACHMENTS];
    size_t count = 1;
    if (frame[0] == STYXRPC_NAMED_VECTOR)
    {
        if (!styxrpc_named_vector_read(frame, size, fields, STYXRPC_NAMED_VECTOR_SLOTS, &count))
        {
            return 0;
        }
    }
    else if (frame[0] == STYXRPC_NAMED_STRUCTURED)
    {
        StyxRpcNamedField snapshot;
        StyxRpcNamedAttachment parts[STYXRPC_NAMED_ATTACHMENTS];
        if (!styxrpc_named_structured_read(frame, size, &snapshot, parts, STYXRPC_NAMED_ATTACHMENTS, &count))
        {
            return 0;
        }
        for (size_t i = 0; i < count; ++i)
        {
            fields[i] = parts[i].reference;
        }
    }
    else if (frame[0] == STYXRPC_NAMED_CELL_REF)
    {
        size_t keys;
        if (!styxrpc_named_cell_path_read(frame, size, NULL, 0, &keys))
        {
            return 0;
        }
        fields[0] = (StyxRpcNamedField){frame, size};
    }
    else
    {
        return 1;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (fields[i].bytes[0] == STYXRPC_NAMED_CELL_REF)
        {
            if (pins->count == pins->capacity)
            {
                size_t capacity = pins->capacity ? 2 * pins->capacity : count;
                NamedCell **items = realloc(pins->items, capacity * sizeof(*items));
                if (!items)
                {
                    return 0;
                }
                pins->items = items;
                pins->capacity = capacity;
            }
            NamedCell *cell = styxrpc_cells_attach(cells, fields[i].bytes + 1);
            if (!cell)
            {
                return 0;
            }
            pins->items[pins->count++] = cell;
        }
    }
    return 1;
}


/* EN/RU: See named_cell_store.h. / См. named_cell_store.h. */
void styxrpc_cells_diagnostics(const NamedCells *cells, size_t *count, size_t *holds)
{
    *count = 0;
    *holds = 0;
    for (const NamedCell *cell = cells->head; cell; cell = cell->next)
    {
        ++*count;
        *holds += cell->refs <= SIZE_MAX - *holds ? cell->refs : SIZE_MAX - *holds;
    }
}
