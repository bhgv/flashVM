/* Copyright (c) 2026 bhgv
 * EN: UniBus control records for the lifetime of a dedicated byte stream.
 * RU: Управляющие записи UniBus для времени жизни отдельного потока байтов.
 */
#ifndef STYXRPC_BULK_CONTROL_H
#define STYXRPC_BULK_CONTROL_H
#include <stddef.h>
#include <stdint.h>
#include "styxrpc/rpc.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_BULK_CONTROL_TYPE "styxrpc.bulk.control"
#define STYXRPC_BULK_CONTROL_VERSION 1U
#define STYXRPC_BULK_CONTROL_BYTES 29U
#define STYXRPC_BULK_TCP 1U
#define STYXRPC_BULK_LOCAL_FIFO 2U

typedef enum StyxRpcBulkAction
{
    STYXRPC_BULK_OFFER = 1,
    STYXRPC_BULK_ACCEPT,
    STYXRPC_BULK_FINISH,
    STYXRPC_BULK_DONE,
    STYXRPC_BULK_ABORT
} StyxRpcBulkAction;

typedef struct StyxRpcBulkRecord
{
    uint64_t id;           /* Nonzero identity scoped to this control session. */
    uint64_t length;       /* Full byte count. ABORT uses zero. */
    uint64_t endpoint;     /* ACCEPT: TCP port on the known peer or local FIFO identity. */
    uint32_t transports;   /* OFFER: supported set. ACCEPT: exactly one selected bit. */
    StyxRpcBulkAction action;
} StyxRpcBulkRecord;

typedef enum StyxRpcBulkPhase
{
    STYXRPC_BULK_IDLE = 0,
    STYXRPC_BULK_OFFERED,
    STYXRPC_BULK_ACCEPTED,
    STYXRPC_BULK_FINISHING,
    STYXRPC_BULK_COMPLETED,
    STYXRPC_BULK_ABORTED
} StyxRpcBulkPhase;

typedef struct StyxRpcBulkState
{
    uint64_t id;
    uint64_t length;
    uint64_t endpoint;
    uint32_t transports;
    StyxRpcBulkPhase phase;
} StyxRpcBulkState;

struct StyxRpcMessagePort;


/* EN: Encode/decode the payload of the registered UniBus message. Return 1
 * on success, leaving outputs unchanged on refusal.
 * RU: Записать/прочитать payload зарегистрированного сообщения UniBus.
 * Вернуть 1 при успехе. При отказе выходные значения сохраняются. */
int styxrpc_bulk_control_write(const StyxRpcBulkRecord *, void *bytes, size_t size);
int styxrpc_bulk_control_read(const void *bytes, size_t size, StyxRpcBulkRecord *);


/* EN: Apply an admitted local or remote control record to one zero-initialized
 * exchange. from_sender identifies the byte producer, independent of which
 * peer owns this copy. For a locally sent FINISH or DONE pass the exact byte
 * count confirmed by the local data worker. Check ownership before applying a
 * newly received OFFER. Refusal leaves the exchange unchanged.
 * RU: Применить местную или удалённую запись к одному обмену, изначально нулевому.
 * from_sender указывает отправителя байтов независимо от владельца этого
 * экземпляра. Для локального FINISH/DONE передать число байтов, подтверждённое
 * местным потоком данных. Перед применением нового OFFER проверить полномочия.
 * При отказе состояние сохраняется. */
int styxrpc_bulk_control_step(StyxRpcBulkState *, const StyxRpcBulkRecord *, int from_sender,
    int local, uint64_t confirmed);


/* EN: Queue a local control record on a port registered for this schema.
 * Advance the state only when UniBus accepts the record into its queue.
 * RU: Поставить локальную запись в очередь порта с регистрацией этой схемы.
 * Менять состояние только после приёма записи в очередь UniBus. */
StyxRpcStatus styxrpc_bulk_message_send(struct StyxRpcMessagePort *, StyxRpcBulkState *,
    const StyxRpcBulkRecord *, int from_sender, uint64_t confirmed);

#ifdef __cplusplus
}
#endif
#endif
