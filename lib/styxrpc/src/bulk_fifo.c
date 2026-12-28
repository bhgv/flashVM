/* Copyright (c) 2026 bhgv
 * EN: Keep one data socket pair apart from the UniBus control port.
 * RU: Обслуживать отдельную пару потоковых сокетов вне управляющего порта UniBus.
 */
#include "styxrpc/bulk_fifo.h"
#include "styxrpc/messages.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <pthread.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

typedef struct BulkPair BulkPair; /* Owns both endpoints. / Владеет обоими концами. */

struct StyxRpcBulkFifo
{
    BulkPair *pair;          /* Shared owner. / Общий владелец. */
    StyxRpcBulkState state;  /* Local control transcript. / Местное состояние обмена. */
    StyxRpcMessagePort *port; /* Borrowed owner-thread port identity. / Идентификатор порта. */
    uint64_t count;          /* Bytes moved in this direction. / Передано в этом направлении. */
    int fd;                  /* Data stream or -1. / Канал данных либо -1. */
    int sender;              /* Data producer if nonzero. / Неноль у отправителя. */
    int ended;               /* Half-close or confirmed EOF. / Окончание записи либо EOF. */
    int failed;              /* Local cancellation or I/O error. / Отмена либо сбой. */
    int closed;              /* Owner retired. / Владелец освободил конец. */
};

struct BulkPair
{
    pthread_mutex_t lock;   /* Serializes both owners and data I/O. / Синхронизация владельцев и I/O. */
    uint64_t id;            /* Authorized identity, never reused in a session. / Разрешённый ID. */
    uint64_t length;        /* Authorized byte count. / Разрешённое число байтов. */
    StyxRpcBulkFifo ends[2]; /* Receiver at 0, sender at 1. / Приёмник 0, отправитель 1. */
};


/* EN/RU: See bulk_fifo.h. / См. bulk_fifo.h. */
int styxrpc_bulk_fifo_create(uint64_t id, uint64_t length,
    StyxRpcBulkFifo **sender, StyxRpcBulkFifo **receiver)
{
    if (!id || !sender || !receiver || sender == receiver)
    {
        return 0;
    }
    BulkPair *pair = calloc(1, sizeof(*pair));
    if (!pair)
    {
        return 0;
    }
    if (pthread_mutex_init(&pair->lock, NULL))
    {
        free(pair);
        return 0;
    }
    pair->id = id;
    pair->length = length;
    for (int i = 0; i < 2; ++i)
    {
        pair->ends[i].fd = -1;
        pair->ends[i].pair = pair;
        pair->ends[i].sender = i;
    }
    *sender = &pair->ends[1];
    *receiver = &pair->ends[0];
    return 1;
}


/* EN: Close the endpoint's data descriptor under the pair lock. Shutdown
 * wakes a data worker polling a duplicate.
 * RU: Закрыть дескриптор данных под мьютексом пары. Shutdown пробуждает
 * поток, ожидающий на дубликате дескриптора. */
static void retire_data(StyxRpcBulkFifo *end)
{
    if (end->fd >= 0)
    {
        shutdown(end->fd, SHUT_RDWR);
        close(end->fd);
        end->fd = -1;
    }
}


/* EN: Retire an unfinished data endpoint, retaining its control state.
 * RU: Закрыть незавершённый канал данных, сохранив управляющее состояние. */
static void fail_data(StyxRpcBulkFifo *end)
{
    if (end->state.phase != STYXRPC_BULK_COMPLETED)
    {
        end->failed = 1;
        retire_data(end);
    }
}


/* EN: Allocate one private FIFO only for a received, authorized offer.
 * RU: Создать отдельный FIFO только для принятого разрешённого предложения. */
static int make_data_pair(BulkPair *pair)
{
    int fd[2];
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0, fd))
    {
        return 0;
    }
    pair->ends[0].fd = fd[0];
    pair->ends[1].fd = fd[1];
    return 1;
}


/* EN: Send the producer's half-close or confirm EOF after exactly length bytes.
 * RU: Завершить запись отправителя либо подтвердить EOF после точного числа байтов. */
static void finish_data(StyxRpcBulkFifo *end)
{
    if (end->sender)
    {
        if (shutdown(end->fd, SHUT_WR) == 0)
        {
            end->ended = 1;
        }
        else
        {
            fail_data(end);
        }
        return;
    }
    unsigned char extra;
    ssize_t count = recv(end->fd, &extra, sizeof(extra), 0);
    if (!count)
    {
        end->ended = 1;
    }
    else if (count > 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR))
    {
        fail_data(end);
    }
}


/* EN: Derive the next local record from exact control and data state, under lock.
 * RU: Вывести следующую местную запись из управляющего состояния и счётчика под мьютексом. */
static StyxRpcBulkRecord next_record(StyxRpcBulkFifo *end)
{
    BulkPair *pair = end->pair;
    StyxRpcBulkPhase phase = end->state.phase;
    StyxRpcBulkRecord record = {.id = pair->id, .length = pair->length};
    if (!end->failed && !end->sender && phase == STYXRPC_BULK_OFFERED &&
        end->fd < 0 && !make_data_pair(pair))
    {
        fail_data(end);
    }
    if (!end->failed && !end->ended && end->count == pair->length &&
        (phase == STYXRPC_BULK_ACCEPTED || phase == STYXRPC_BULK_FINISHING))
    {
        finish_data(end);
    }
    if (end->failed)
    {
        record.action = STYXRPC_BULK_ABORT;
        record.length = 0;
    }
    else if (end->sender && phase == STYXRPC_BULK_IDLE)
    {
        record.action = STYXRPC_BULK_OFFER;
        record.transports = STYXRPC_BULK_LOCAL_FIFO;
    }
    else if (!end->sender && phase == STYXRPC_BULK_OFFERED)
    {
        record.action = STYXRPC_BULK_ACCEPT;
        record.transports = STYXRPC_BULK_LOCAL_FIFO;
        record.endpoint = pair->id;
    }
    else if (end->sender && phase == STYXRPC_BULK_ACCEPTED && end->ended)
    {
        record.action = STYXRPC_BULK_FINISH;
    }
    else if (!end->sender && phase == STYXRPC_BULK_FINISHING && end->ended)
    {
        record.action = STYXRPC_BULK_DONE;
    }
    return record;
}


/* EN: Bind the local port once, then enqueue at most one control record.
 * The pair mutex is held. UniBus queue insertion has no transport wait.
 * RU: Один раз привязать местный порт и поставить не более одной записи.
 * Мьютекс удерживается. Постановка в очередь UniBus не ждёт транспорт. */
static StyxRpcStatus step_locked(StyxRpcBulkFifo *end, StyxRpcMessagePort *port)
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
    StyxRpcBulkFifo *peer = &end->pair->ends[!end->sender];
    if (peer->closed && peer->state.phase != STYXRPC_BULK_COMPLETED)
    {
        fail_data(end);
    }
    if (end->state.phase == STYXRPC_BULK_ABORTED ||
        (end->state.phase == STYXRPC_BULK_IDLE && end->failed))
    {
        return STYXRPC_INVALID;
    }
    StyxRpcBulkRecord record = next_record(end);
    if (record.action)
    {
        StyxRpcStatus sent = styxrpc_bulk_message_send(port, &end->state, &record, end->sender, end->count);
        if (sent == STYXRPC_INVALID)
        {
            fail_data(end);
            return STYXRPC_INVALID;
        }
        if (sent == STYXRPC_OK && record.action == STYXRPC_BULK_DONE)
        {
            retire_data(end);
            return STYXRPC_OK;
        }
        if (sent == STYXRPC_OK && record.action == STYXRPC_BULK_ABORT)
        {
            return STYXRPC_INVALID;
        }
    }
    return STYXRPC_MORE;
}


/* EN/RU: See bulk_fifo.h. / См. bulk_fifo.h. */
StyxRpcStatus styxrpc_bulk_fifo_step(StyxRpcBulkFifo *end, StyxRpcMessagePort *port)
{
    if (!end || !port)
    {
        return STYXRPC_INVALID;
    }
    pthread_mutex_lock(&end->pair->lock);
    StyxRpcStatus status = step_locked(end, port);
    pthread_mutex_unlock(&end->pair->lock);
    return status;
}


/* EN: Admit the peer record on this exact pre-authorized local exchange.
 * The pair mutex is held. A late ABORT on a retired exchange is harmless.
 * RU: Принять запись пары в точном разрешённом обмене под мьютексом.
 * Поздняя отмена завершённого обмена безвредна. */
static int admit(StyxRpcBulkFifo *end, const StyxRpcBulkRecord *record)
{
    if (record->id != end->pair->id)
    {
        return 0;
    }
    if (record->action == STYXRPC_BULK_ABORT)
    {
        if (end->state.phase == STYXRPC_BULK_COMPLETED || end->state.phase == STYXRPC_BULK_ABORTED)
        {
            return 1;
        }
    }
    else if (record->length != end->pair->length ||
        (record->action == STYXRPC_BULK_OFFER && !(record->transports & STYXRPC_BULK_LOCAL_FIFO)) ||
        (record->action == STYXRPC_BULK_ACCEPT && (record->transports != STYXRPC_BULK_LOCAL_FIFO ||
            record->endpoint != end->pair->id ||
            end->pair->ends[0].state.endpoint != record->endpoint)))
    {
        return 0;
    }
    if (end->state.phase == STYXRPC_BULK_ABORTED)
    {
        /* Crossed control records can arrive after local cancellation. */
        return 1;
    }
    return styxrpc_bulk_control_step(&end->state, record, !end->sender, 0, 0);
}


/* EN/RU: See bulk_fifo.h. / См. bulk_fifo.h. */
int styxrpc_bulk_fifo_control_recv(StyxRpcMessagePort *port, void *context,
    const void *payload, size_t size)
{
    StyxRpcBulkFifo *end = context;
    StyxRpcBulkRecord record;
    if (!end || !port || !styxrpc_bulk_control_read(payload, size, &record))
    {
        return 0;
    }
    pthread_mutex_lock(&end->pair->lock);
    int ok = (!end->port || end->port == port) && admit(end, &record);
    if (ok)
    {
        if (end->state.phase == STYXRPC_BULK_ABORTED || end->state.phase == STYXRPC_BULK_COMPLETED)
        {
            retire_data(end);
        }
        step_locked(end, port);
    }
    pthread_mutex_unlock(&end->pair->lock);
    return ok;
}


/* EN: Move available bytes up to the exact remaining count with no wait.
 * read and write select a direction. The caller's storage is borrowed until return.
 * RU: Неблокирующе передать до точного оставшегося числа байтов.
 * read и write задают направление. Буфер заимствуется до возврата. */
static StyxRpcStatus transfer(StyxRpcBulkFifo *end, void *read, const void *write,
    size_t size, size_t *used)
{
    if (end->failed || end->state.phase == STYXRPC_BULK_ABORTED)
    {
        return STYXRPC_INVALID;
    }
    if (end->state.phase < STYXRPC_BULK_ACCEPTED)
    {
        return STYXRPC_MORE;
    }
    uint64_t remaining = end->pair->length - end->count;
    if (!remaining || !size)
    {
        return STYXRPC_OK;
    }
    if (size > remaining)
    {
        size = (size_t)remaining;
    }
    if (size > (size_t)SSIZE_MAX)
    {
        size = (size_t)SSIZE_MAX;
    }
    ssize_t count = end->sender ? send(end->fd, write, size, MSG_NOSIGNAL) : recv(end->fd, read, size, 0);
    if (count > 0)
    {
        end->count += (size_t)count;
        *used = (size_t)count;
        return STYXRPC_OK;
    }
    if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
    {
        return STYXRPC_MORE;
    }
    fail_data(end);
    return STYXRPC_INVALID;
}


/* EN: Validate caller buffers, then run one locked nonblocking I/O operation.
 * RU: Проверить буферы и выполнить одну неблокирующую операцию под мьютексом. */
static StyxRpcStatus io(StyxRpcBulkFifo *end, int sender, void *read, const void *write,
    size_t size, size_t *used)
{
    if (!used)
    {
        return STYXRPC_INVALID;
    }
    *used = 0;
    if (!end || end->sender != sender || (size && !read && !write))
    {
        return STYXRPC_INVALID;
    }
    pthread_mutex_lock(&end->pair->lock);
    StyxRpcStatus status = transfer(end, read, write, size, used);
    pthread_mutex_unlock(&end->pair->lock);
    return status;
}


/* EN/RU: See bulk_fifo.h. / См. bulk_fifo.h. */
StyxRpcStatus styxrpc_bulk_fifo_send(StyxRpcBulkFifo *end, const void *bytes, size_t size, size_t *used)
{
    return io(end, 1, NULL, bytes, size, used);
}


/* EN/RU: See bulk_fifo.h. / См. bulk_fifo.h. */
StyxRpcStatus styxrpc_bulk_fifo_recv(StyxRpcBulkFifo *end, void *bytes, size_t size, size_t *used)
{
    return io(end, 0, bytes, NULL, size, used);
}


/* EN/RU: See bulk_fifo.h. / См. bulk_fifo.h. */
StyxRpcStatus styxrpc_bulk_fifo_wait(StyxRpcBulkFifo *end, int timeout_ms)
{
    if (!end || timeout_ms < -1)
    {
        return STYXRPC_INVALID;
    }
    BulkPair *pair = end->pair;
    pthread_mutex_lock(&pair->lock);
    StyxRpcStatus state = end->failed || end->state.phase == STYXRPC_BULK_ABORTED ?
        STYXRPC_INVALID : STYXRPC_MORE;
    if (state == STYXRPC_MORE && end->state.phase >= STYXRPC_BULK_ACCEPTED)
    {
        state = STYXRPC_OK;
    }
    int data_expected = state == STYXRPC_OK && end->count < pair->length;
    int fd = data_expected ? fcntl(end->fd, F_DUPFD_CLOEXEC, 0) : -1;
    pthread_mutex_unlock(&pair->lock);
    if (!data_expected)
    {
        return state;
    }
    if (fd < 0)
    {
        return STYXRPC_INVALID;
    }
    struct pollfd pending = {.fd = fd, .events = end->sender ? POLLOUT : POLLIN};
    int ready = poll(&pending, 1, timeout_ms);
    int interrupted = ready < 0 && errno == EINTR;
    close(fd);
    pthread_mutex_lock(&pair->lock);
    int failed = end->failed || end->state.phase == STYXRPC_BULK_ABORTED;
    pthread_mutex_unlock(&pair->lock);
    if (failed || (ready < 0 && !interrupted) || (pending.revents & POLLNVAL))
    {
        return STYXRPC_INVALID;
    }
    return ready > 0 ? STYXRPC_OK : STYXRPC_MORE;
}


/* EN/RU: See bulk_fifo.h. / См. bulk_fifo.h. */
void styxrpc_bulk_fifo_cancel(StyxRpcBulkFifo *end)
{
    if (end)
    {
        pthread_mutex_lock(&end->pair->lock);
        fail_data(end);
        pthread_mutex_unlock(&end->pair->lock);
    }
}


/* EN/RU: See bulk_fifo.h. / См. bulk_fifo.h. */
void styxrpc_bulk_fifo_close(StyxRpcBulkFifo *end)
{
    if (!end)
    {
        return;
    }
    BulkPair *pair = end->pair;
    pthread_mutex_lock(&pair->lock);
    retire_data(end);
    end->closed = 1;
    int last = pair->ends[!end->sender].closed;
    pthread_mutex_unlock(&pair->lock);
    if (last)
    {
        pthread_mutex_destroy(&pair->lock);
        free(pair);
    }
}
