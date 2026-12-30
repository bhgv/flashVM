/* Copyright (c) 2026 bhgv
 * EN: Ordinary sequential event records and immutable metadata; exclusive data fid.
 * RU: Обычные последовательные события и метаданные; исключительный fid данных.
 */
#include "input_tree.h"
#include "phy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_ROOT 0U /* Root Qid. */
#define INPUT_DATA 1U /* Ordered event stream Qid. */
#define INPUT_CTL 2U /* Read-only metadata Qid. */


struct DvmInputTree
{
    const DvmInputDriver *driver; /* Borrowed immutable callback table. */
    void *state; /* Borrowed provider state. */
    unsigned contacts; /* Declared maximum simultaneous touch points. */
    int active; /* One admitted data fid on this publication's server owner. */
    size_t length; /* Metadata length excluding terminator. */
    char control[STYXRPC_INPUT_CTL_BYTES]; /* Canonical metadata. */
    StyxRpcEntry entries[2]; /* Stable children. */
};


/* EN: A data fid retains one encoded event during fragmented reads.
 * RU: Fid данных удерживает одно кодированное событие при частичных чтениях. */
typedef struct InputFid
{
    DvmInputTree *tree; /* Borrowed until close. */
    void *handle; /* Driver-owned capture. */
    uint64_t position; /* Exact expected stream offset. */
    size_t cursor; /* Next byte in the record, bytes means empty. */
    int data; /* Data fid, not control. */
    int failed; /* Uncertain stream cannot be reused. */
    unsigned char record[STYXRPC_INPUT_BYTES]; /* One owned full record. */
} InputFid;


/* EN: Enumerate the two children in stable order.
 * RU: Перечислить двух потомков в постоянном порядке. */
static const StyxRpcEntry *enumerate(void *context, uint64_t directory, size_t index)
{
    DvmInputTree *tree = context;
    return directory == INPUT_ROOT && index < 2 ? &tree->entries[index] : NULL;
}


/* EN: Return stable modes and static control length, no finite input length.
 * RU: Вернуть режимы и размер метаданных; длина потока не конечна. */
static int node_stat(void *context, uint64_t id, StyxRpcNode *node)
{
    DvmInputTree *tree = context;
    memset(node, 0, sizeof(*node));
    if (id == INPUT_ROOT)
    {
        node->entry = (StyxRpcEntry){INPUT_ROOT, "/", 0555, 1};
    }
    else if (id == INPUT_DATA || id == INPUT_CTL)
    {
        node->entry = tree->entries[id - 1U];
        node->length = id == INPUT_CTL ? tree->length : 0;
    }
    else
    {
        return 0;
    }
    return 1;
}


/* EN: Read-only admission. No second active data fid or reuse before close.
 * RU: Допуск только чтения; второй fid данных запрещён до закрытия. */
static int node_open(void *context, uint64_t id, unsigned access, void **cookie)
{
    DvmInputTree *tree = context;
    if (access != STYXRPC_READ || (id != INPUT_DATA && id != INPUT_CTL) ||
        (id == INPUT_DATA && tree->active))
    {
        return 0;
    }
    InputFid *fid = calloc(1, sizeof(*fid));
    if (!fid)
    {
        return 0;
    }
    fid->tree = tree;
    fid->data = id == INPUT_DATA;
    if (fid->data)
    {
        if (!tree->driver->open(tree->state, &fid->handle))
        {
            free(fid);
            return 0;
        }
        tree->active = 1;
        fid->cursor = sizeof(fid->record);
    }
    *cookie = fid;
    return 1;
}


/* EN: Observe cancellation of this exact deferred read.
 * RU: Проверить отмену именно текущего отложенного чтения. */
static int cancelled(void *state)
{
    (void)state;
    return styxrpc_server_io_cancelled();
}


/* EN: Fill one record only when needed. A possibly consumed cancelled event
 * poisons the fid. Never cross into the next event in one provider read.
 * RU: Заполнить одну запись при необходимости. При возможном потреблении
 * отменённого события отравить fid. Не переходить к следующему событию. */
static int data_recv(InputFid *fid, uint64_t offset, void *bytes, size_t capacity, size_t *used)
{
    if (fid->failed || offset != fid->position || capacity > UINT64_MAX - offset || cancelled(NULL))
    {
        return 0;
    }
    if (!capacity)
    {
        return 1;
    }
    if (fid->cursor == sizeof(fid->record))
    {
        StyxRpcInputEvent event = {0};
        if (!fid->tree->driver->recv(fid->handle, &event, cancelled, NULL) ||
            cancelled(NULL) || (event.kind == STYXRPC_INPUT_TOUCH && !fid->tree->contacts) ||
            !styxrpc_input_encode(&event, fid->record, sizeof(fid->record)))
        {
            fid->failed = 1;
            return 0;
        }
        fid->cursor = 0;
    }
    size_t remain = sizeof(fid->record) - fid->cursor;
    size_t take = capacity < remain ? capacity : remain;
    memcpy(bytes, fid->record + fid->cursor, take);
    if (cancelled(NULL))
    {
        fid->failed = 1;
        return 0;
    }
    fid->cursor += take;
    fid->position += take;
    *used = take;
    return 1;
}


/* EN: Ordinary control positional read, optional retirement observation.
 * RU: Обычное позиционное чтение ctl, необязательное наблюдение завершения. */
static int node_recv(void *cookie, uint64_t offset, void *bytes, size_t capacity, size_t *used)
{
    InputFid *fid = cookie;
    *used = 0;
    if (fid->data)
    {
        return data_recv(fid, offset, bytes, capacity, used);
    }
    if (offset == STYXRPC_INPUT_CTL_RETIRE_OFFSET && capacity == 1)
    {
        *(unsigned char *)bytes = styxrpc_server_io_retiring() ?
            STYXRPC_INPUT_CTL_RETIRING : STYXRPC_INPUT_CTL_IDLE;
        *used = 1;
    }
    else if (offset < fid->tree->length)
    {
        size_t remain = fid->tree->length - (size_t)offset;
        *used = capacity < remain ? capacity : remain;
        if (*used)
        {
            memcpy(bytes, fid->tree->control + (size_t)offset, *used);
        }
    }
    return 1;
}


/* EN: Close once, after deferred requests retire, then admit another reader.
 * RU: Закрыть после завершения отложенных запросов, затем допустить нового читателя. */
static void node_close(void *cookie)
{
    InputFid *fid = cookie;
    if (fid->data)
    {
        fid->tree->driver->close(fid->handle);
        fid->tree->active = 0;
    }
    free(fid);
}


/* EN: Only streaming input waits in the existing deferred worker.
 * RU: Только потоковый ввод ожидает в существующем отложенном worker. */
static unsigned defer_input(void *context, uint64_t id)
{
    (void)context;
    return id == INPUT_DATA ? STYXRPC_READ : 0;
}

static const StyxRpcTree callbacks = {{enumerate, node_open, node_recv, NULL, node_close},
    node_stat}; /* Immutable read-only callbacks. */


/* EN/RU: Contract in input_tree.h. / Контракт в input_tree.h. */
DvmInputTree *dvm_input_tree_create(const DvmInputDriver *driver, void *state, unsigned contacts)
{
    if (!driver || !driver->open || !driver->recv || !driver->close ||
        contacts > STYXRPC_INPUT_MAX_CONTACTS)
    {
        return NULL;
    }
    DvmInputTree *tree = calloc(1, sizeof(*tree));
    if (!tree)
    {
        return NULL;
    }
    tree->driver = driver;
    tree->state = state;
    tree->contacts = contacts;
    int length = snprintf(tree->control, sizeof(tree->control), STYXRPC_INPUT_CTL_FORMAT, contacts);
    if (length <= 0 || (size_t)length >= sizeof(tree->control))
    {
        free(tree);
        return NULL;
    }
    tree->length = (size_t)length;
    tree->entries[0] = (StyxRpcEntry){INPUT_DATA, "input", 0444, 0};
    tree->entries[1] = (StyxRpcEntry){INPUT_CTL, "inputctl", 0444, 0};
    return tree;
}


/* EN/RU: Contract in input_tree.h. / Контракт в input_tree.h. */
StyxRpcServer *dvm_input_tree_serve(DvmInputTree *tree, struct RemotePhy *phy)
{
    if (!tree)
    {
        phyfree(phy);
        return NULL;
    }
    StyxRpcServer *server = styxrpc_server_create(phy, &callbacks, tree);
    if (server && !styxrpc_server_enable_deferred_io(server, defer_input))
    {
        styxrpc_server_destroy(server);
        return NULL;
    }
    return server;
}


/* EN/RU: Contract in input_tree.h. / Контракт в input_tree.h. */
void dvm_input_tree_destroy(DvmInputTree *tree)
{
    free(tree);
}
