/* Copyright (c) 2026 bhgv
 * EN: UniBus control owner for authenticated one-shot TCP data workers.
 * RU: Владелец управления UniBus для разовых аутентифицированных потоков TCP.
 */
#include "bulk_tcp_internal.h"
#include "styxrpc/messages.h"
#include <errno.h>
#include <openssl/crypto.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <unistd.h>


/* EN/RU: See bulk_tcp.h. / См. bulk_tcp.h. */
StyxRpcBulkTcp *styxrpc_bulk_tcp_create(const StyxRpcBulkTcpConfig *config)
{
    if (!config || !config->id || !config->key || !config->address ||
        !config->buffer_bytes || config->idle_ms <= 0 ||
        ((!config->produce) == (!config->consume)))
    {
        return NULL;
    }
    StyxRpcBulkTcp *end = calloc(1, sizeof(*end));
    if (!end)
    {
        return NULL;
    }
    end->listener = -1;
    end->worker_listener = -1;
    if (!styxrpc_bulk_tcp_address(end, config->address) || pthread_mutex_init(&end->lock, NULL))
    {
        free(end);
        return NULL;
    }
    end->wake = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (end->wake < 0)
    {
        pthread_mutex_destroy(&end->lock);
        free(end);
        return NULL;
    }
    end->config = *config;
    end->config.key = NULL;
    end->config.address = NULL;
    memcpy(end->key, config->key, sizeof(end->key));
    for (size_t i = 0; i < sizeof(end->identity); ++i)
    {
        end->identity[i] = (unsigned char)(config->id >> (8 * (sizeof(end->identity) - i - 1)));
    }
    return end;
}


/* EN: Retire any unassigned listener and wake the worker. Hold the endpoint lock.
 * RU: Закрыть невыданный слушатель и разбудить работника под мьютексом конца. */
static void stop_locked(StyxRpcBulkTcp *end)
{
    if (!__atomic_exchange_n(&end->stop, 1, __ATOMIC_ACQ_REL))
    {
        while (eventfd_write(end->wake, 1) < 0 && errno == EINTR)
        {
        }
    }
    if (end->listener >= 0)
    {
        close(end->listener);
        end->listener = -1;
    }
}


/* EN: Start a data worker once, assigning the listener exclusively to it.
 * RU: Один раз запустить работника данных, передав слушатель только ему. */
static void start_locked(StyxRpcBulkTcp *end)
{
    end->worker_listener = end->listener;
    end->outcome = BULK_TCP_RUNNING;
    if (pthread_create(&end->thread, NULL, styxrpc_bulk_tcp_worker, end))
    {
        end->outcome = BULK_TCP_FAILED;
        end->worker_listener = -1;
        stop_locked(end);
    }
    else
    {
        end->started = 1;
        end->listener = -1;
    }
}


/* EN: Queue a record under the distinct TLS schema. Commit only after admission to the port.
 * RU: Поставить запись отдельной схемы TLS в очередь. Фиксировать после приёма портом. */
static StyxRpcStatus enqueue(StyxRpcBulkTcp *end, const StyxRpcBulkRecord *record)
{
    unsigned char bytes[STYXRPC_BULK_CONTROL_BYTES];
    StyxRpcBulkState next = end->state;
    uint64_t confirmed = end->outcome == BULK_TCP_ENDED ? end->config.length : 0;
    if (!styxrpc_bulk_control_step(&next, record, end->config.produce != NULL, 1, confirmed) ||
        !styxrpc_bulk_control_write(record, bytes, sizeof(bytes)))
    {
        return STYXRPC_INVALID;
    }
    StyxRpcStatus status = styxrpc_message_send(end->port, STYXRPC_BULK_TCP_TYPE,
        STYXRPC_BULK_TCP_VERSION, bytes, sizeof(bytes));
    if (status == STYXRPC_OK)
    {
        end->state = next;
    }
    return status;
}


/* EN: Select the next local control record with the endpoint locked.
 * RU: Выбрать следующую местную запись под мьютексом конца. */
static StyxRpcBulkAction next_action(const StyxRpcBulkTcp *end)
{
    int sender = end->config.produce != NULL;
    if (__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE) || end->outcome == BULK_TCP_FAILED)
    {
        return STYXRPC_BULK_ABORT;
    }
    if (sender && end->state.phase == STYXRPC_BULK_IDLE)
    {
        return STYXRPC_BULK_OFFER;
    }
    if (!sender && end->state.phase == STYXRPC_BULK_OFFERED)
    {
        return STYXRPC_BULK_ACCEPT;
    }
    if (end->outcome == BULK_TCP_ENDED)
    {
        if (sender && end->state.phase == STYXRPC_BULK_ACCEPTED)
        {
            return STYXRPC_BULK_FINISH;
        }
        if (!sender && end->state.phase == STYXRPC_BULK_FINISHING)
        {
            return STYXRPC_BULK_DONE;
        }
    }
    return 0;
}


/* EN: Bind the owner port and queue at most one record, with no wire wait.
 * RU: Привязать порт владельца и поставить одну запись без ожидания передачи. */
static StyxRpcStatus step_locked(StyxRpcBulkTcp *end, StyxRpcMessagePort *port)
{
    if (end->port && end->port != port)
    {
        return STYXRPC_INVALID;
    }
    end->port = port;
    if (end->state.phase == STYXRPC_BULK_COMPLETED)
    {
        return STYXRPC_OK;
    }
    if (end->state.phase == STYXRPC_BULK_ABORTED)
    {
        return end->outcome == BULK_TCP_FAILED ? STYXRPC_INVALID : STYXRPC_CANCELLED;
    }
    StyxRpcBulkAction action = next_action(end);
    if (action == STYXRPC_BULK_ACCEPT && end->listener < 0)
    {
        end->listener = styxrpc_bulk_tcp_listen(end);
        if (end->listener < 0)
        {
            end->outcome = BULK_TCP_FAILED;
            action = STYXRPC_BULK_ABORT;
        }
    }
    if (!action)
    {
        return STYXRPC_MORE;
    }
    if (action == STYXRPC_BULK_ABORT && end->state.phase == STYXRPC_BULK_IDLE)
    {
        return STYXRPC_CANCELLED;
    }
    StyxRpcBulkRecord record = {.id = end->config.id, .action = action,
        .length = action == STYXRPC_BULK_ABORT ? 0 : end->config.length};
    if (action == STYXRPC_BULK_OFFER || action == STYXRPC_BULK_ACCEPT)
    {
        record.transports = STYXRPC_BULK_TCP;
        record.endpoint = action == STYXRPC_BULK_ACCEPT ? end->tcp_port : 0;
    }
    StyxRpcStatus queued = enqueue(end, &record);
    if (queued == STYXRPC_INVALID)
    {
        stop_locked(end);
        return queued;
    }
    if (queued == STYXRPC_MORE)
    {
        return queued;
    }
    if (action == STYXRPC_BULK_ACCEPT)
    {
        start_locked(end);
    }
    else if (action == STYXRPC_BULK_DONE)
    {
        return STYXRPC_OK;
    }
    else if (action == STYXRPC_BULK_ABORT)
    {
        stop_locked(end);
        return end->outcome == BULK_TCP_FAILED ? STYXRPC_INVALID : STYXRPC_CANCELLED;
    }
    return STYXRPC_MORE;
}


/* EN/RU: See bulk_tcp.h. / См. bulk_tcp.h. */
StyxRpcStatus styxrpc_bulk_tcp_step(StyxRpcBulkTcp *end, StyxRpcMessagePort *port)
{
    if (!end || !port)
    {
        return STYXRPC_INVALID;
    }
    pthread_mutex_lock(&end->lock);
    StyxRpcStatus result = step_locked(end, port);
    pthread_mutex_unlock(&end->lock);
    return result;
}


/* EN: Check the owner, exact preauthorized ID and length before applying a peer record.
 * RU: Проверить владельца, разрешённые ID и размер перед применением записи пары. */
static int admit(StyxRpcBulkTcp *end, StyxRpcMessagePort *port, const StyxRpcBulkRecord *record)
{
    if ((end->port && end->port != port) || record->id != end->config.id ||
        (record->action != STYXRPC_BULK_ABORT && record->length != end->config.length) ||
        ((record->action == STYXRPC_BULK_ACCEPT || record->action == STYXRPC_BULK_OFFER) &&
            record->transports != STYXRPC_BULK_TCP))
    {
        return 0;
    }
    if (end->state.phase == STYXRPC_BULK_ABORTED ||
        (end->state.phase == STYXRPC_BULK_COMPLETED && record->action == STYXRPC_BULK_ABORT) ||
        (end->state.phase == STYXRPC_BULK_FINISHING && record->action == STYXRPC_BULK_DONE &&
            __atomic_load_n(&end->stop, __ATOMIC_ACQUIRE)))
    {
        return 1;
    }
    int sender = end->config.produce != NULL;
    if (!styxrpc_bulk_control_step(&end->state, record, !sender, 0, 0))
    {
        return 0;
    }
    if (record->action == STYXRPC_BULK_ACCEPT && !__atomic_load_n(&end->stop, __ATOMIC_ACQUIRE))
    {
        end->tcp_port = (unsigned)record->endpoint;
        start_locked(end);
    }
    else if (record->action == STYXRPC_BULK_ABORT)
    {
        stop_locked(end);
    }
    return 1;
}


/* EN/RU: See bulk_tcp.h. / См. bulk_tcp.h. */
int styxrpc_bulk_tcp_control_recv(StyxRpcMessagePort *port, void *context,
    const void *payload, size_t size)
{
    StyxRpcBulkTcp *end = context;
    StyxRpcBulkRecord record;
    if (!end || !port || !styxrpc_bulk_control_read(payload, size, &record))
    {
        return 0;
    }
    pthread_mutex_lock(&end->lock);
    int ok = admit(end, port, &record);
    if (ok)
    {
        step_locked(end, port);
    }
    pthread_mutex_unlock(&end->lock);
    return ok;
}


/* EN/RU: See bulk_tcp.h. / См. bulk_tcp.h. */
void styxrpc_bulk_tcp_cancel(StyxRpcBulkTcp *end)
{
    if (end)
    {
        pthread_mutex_lock(&end->lock);
        if (end->state.phase != STYXRPC_BULK_COMPLETED)
        {
            stop_locked(end);
        }
        pthread_mutex_unlock(&end->lock);
    }
}


/* EN/RU: See bulk_tcp.h. / См. bulk_tcp.h. */
void styxrpc_bulk_tcp_close(StyxRpcBulkTcp *end)
{
    if (!end)
    {
        return;
    }
    styxrpc_bulk_tcp_cancel(end);
    if (end->started)
    {
        pthread_join(end->thread, NULL);
    }
    close(end->wake);
    OPENSSL_cleanse(end->key, sizeof(end->key));
    pthread_mutex_destroy(&end->lock);
    free(end);
}
