/* Copyright (c) 2026 bhgv
 * EN: Run nonblocking TCP, frame NUL-delimited bytes and exchange bounded copy queues.
 * RU: Обслуживать TCP без блокировок и обмениваться ограниченными пакетами с разделителем NUL.
 */
#ifdef OS_PORTS
#include "xml_socket_job.hpp"
#include "../../details/vector.hpp"
#include "channel_sync.h"
#include "network/socket.h"
#include "thread_port.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace
{
const size_t max_packet = 1024UL * 1024UL;   /* Maximum bytes in one XMLSocket message. */
const size_t max_queue = 2 * max_packet;    /* Maximum bytes retained in either direction. */
const unsigned int max_packets = 128;     /* Also bound empty-message traffic. */
const size_t receive_size = 8192;           /* Stack buffer for each native read. */
const unsigned long readiness_ms = 10;     /* Bound cancellation and outgoing wake latency. */


/* EN: Create one packet with trailing NUL for the wire, or return null.
 * RU: Создать пакет с завершающим NUL для отправки либо вернуть null. */
FVM_XmlSocketPacket *copy_packet(const char *data, size_t size)
{
    if (size > max_packet)
    {
        return 0;
    }
    FVM_XmlSocketPacket *packet = static_cast<FVM_XmlSocketPacket *>(
        std::malloc(sizeof(FVM_XmlSocketPacket) + size + 1));
    if (packet)
    {
        packet->next = 0;
        packet->size = size;
        char *bytes = reinterpret_cast<char *>(packet + 1);
        if (size)
        {
            std::memcpy(bytes, data, size);
        }
        bytes[size] = '\0';
    }
    return packet;
}


/* EN: Own a bounded FIFO. The caller serializes access during worker lifetime.
 * RU: Владеть ограниченной очередью FIFO. Доступ синхронизируется вызывающим кодом. */
struct Queue
{
    FVM_XmlSocketPacket *head; /* Oldest packet or null. */
    FVM_XmlSocketPacket *tail; /* Newest packet or null. */
    size_t bytes;             /* Count including all framing NUL bytes. */
    unsigned int count;      /* Count including empty packets. */


    /* EN: Prepare an empty queue. / RU: Подготовить пустую очередь. */
    Queue() : head(0), tail(0), bytes(0), count(0)
    {
    }


    /* EN: Adopt packet if there is capacity. / RU: Принять packet при наличии места. */
    bool push(FVM_XmlSocketPacket *packet)
    {
        if (count == max_packets || packet->size + 1 > max_queue - bytes)
        {
            return false;
        }
        if (tail)
        {
            tail->next = packet;
        }
        else
        {
            head = packet;
        }
        tail = packet;
        bytes += packet->size + 1;
        ++count;
        return true;
    }


    /* EN: Transfer the oldest packet to the caller. / RU: Передать старый пакет вызывающему. */
    FVM_XmlSocketPacket *pop()
    {
        FVM_XmlSocketPacket *packet = head;
        if (packet)
        {
            head = packet->next;
            if (!head)
            {
                tail = 0;
            }
            packet->next = 0;
            bytes -= packet->size + 1;
            --count;
        }
        return packet;
    }


    /* EN: Release remaining packets after the worker joins. / RU: Освободить оставшиеся пакеты после остановки. */
    ~Queue()
    {
        while (head)
        {
            std::free(pop());
        }
    }
};
}


/* EN: Thread-owned TCP attempt with a bounded non-script exchange under sync.
 * RU: Соединение в рабочем потоке с ограниченным обменом без объектов скрипта. */
struct FVM_XmlSocketJob
{
    FVM_PortThread *thread;       /* TCP worker, joined only after quiescence or on teardown. */
    FVM_PortSync *sync;           /* Guards queue links and shared flags. */
    char host[FVM_XML_SOCKET_HOST_BYTES]; /* Immutable normalized hostname, including NUL. */
    char port[6];                /* Immutable decimal TCP port, including NUL. */
    unsigned int destination;    /* Numeric TCP destination port. */
    FVM_XmlSocketPolicyProbe policy; /* Copied policy endpoints and source identity, or no probes. */
    Queue incoming, outgoing;    /* Copied messages owned by this attempt. */
    size_t pending;               /* EN: Unsent raw bytes. RU: Неотправленные двоичные байты. */
    double total;                 /* EN: Accepted raw bytes. RU: Принятые двоичные байты. */
    bool progress_dirty;          /* EN: Native writes since poll. RU: Записи после опроса. */
    bool raw;                     /* Transfer counted bytes without XMLSocket framing. */
    bool cancelled;              /* Owner no longer accepts events. */
    bool connected;              /* TCP establishment was published. */
    bool initial_delivered;       /* Owner consumed the success or failure notification. */
    bool finished;               /* TCP and worker buffers have been released. */


    /* EN: Initialize flags before publication. / RU: Инициализировать флаги до публикации. */
    FVM_XmlSocketJob() : thread(0), sync(0), destination(0), policy(),
        pending(0), total(0), progress_dirty(false), raw(false), cancelled(false), connected(false),
        initial_delivered(false), finished(false)
    {
    }
};

namespace
{


/* EN: Check cancellation from the TCP worker, without DNS or socket operations under the mutex.
 * RU: Проверить отмену в потоке TCP без DNS и сетевых вызовов под мьютексом. */
int cancelled(void *opaque)
{
    FVM_XmlSocketJob *job = static_cast<FVM_XmlSocketJob *>(opaque);
    fvm_port_sync_lock(job->sync);
    const bool stop = job->cancelled;
    fvm_port_sync_unlock(job->sync);
    return stop;
}


/* EN: Copy counted data into the incoming queue shared with the owner.
 * RU: Скопировать байты с известной длиной в общую очередь входящих данных. */
bool publish(FVM_XmlSocketJob *job, const char *input, size_t size)
{
    FVM_XmlSocketPacket *packet = copy_packet(input, size);
    if (!packet)
    {
        return false;
    }
    fvm_port_sync_lock(job->sync);
    const bool queued = !job->cancelled && job->incoming.push(packet);
    fvm_port_sync_unlock(job->sync);
    if (!queued)
    {
        std::free(packet);
    }
    return queued;
}


/* EN: Assemble and publish every complete frame in input; retain only the incomplete suffix.
 * RU: Собрать и передать все полные пакеты input, удерживая только незавершённый хвост. */
bool receive(FVM_XmlSocketJob *job, fvm_detail::vector<char> &partial, size_t &capacity, const char *input, size_t count)
{
    while (count)
    {
        const char *end = static_cast<const char *>(std::memchr(input, 0, count));
        const size_t size = end ? static_cast<size_t>(end - input) : count;
        const size_t previous = partial.size();
        if (size > max_packet - previous)
        {
            return false;
        }
        if (previous || !end)
        {
            const size_t needed = previous + size;
            if (needed > capacity)
            {
                const size_t doubled = capacity ? 2 * capacity : receive_size;
                const size_t grown = doubled > max_packet ? max_packet : doubled;
                capacity = needed > grown ? needed : grown;
                partial.reserve(capacity);
            }
            partial.resize(needed);
            if (size)
            {
                std::memcpy(partial.begin() + previous, input, size);
            }
        }
        if (!end)
        {
            return true;
        }
        if (!publish(job, previous ? partial.begin() : input, previous + size))
        {
            return false;
        }
        partial.clear();
        input = end + 1;
        count -= size + 1;
    }
    return true;
}


/* EN: Service reads and partial writes until EOF, cancellation, or error.
 * RU: Обслуживать чтение и частичную запись до EOF, отмены либо ошибки. */
void transfer(FVM_XmlSocketJob *job, FVM_NetSocket *socket)
{
    fvm_detail::vector<char> partial;
    char input[receive_size];
    size_t offset = 0, capacity = 0;
    for (;;)
    {
        fvm_port_sync_lock(job->sync);
        const bool stop = job->cancelled;
        const FVM_XmlSocketPacket *packet = job->outgoing.head;
        fvm_port_sync_unlock(job->sync);
        if (stop)
        {
            return;
        }
        const int ready = fvm_net_stream_poll(socket, packet != 0, readiness_ms);
        if (ready == FVM_NET_STREAM_ERROR)
        {
            return;
        }
        if (ready & FVM_NET_STREAM_READ)
        {
            size_t count = 0;
            const int status = fvm_net_stream_read(socket, input, sizeof(input), &count);
            if (status < 0 || (status > 0 && (!count || !(job->raw ?
                publish(job, input, count) : receive(job, partial, capacity, input, count)))))
            {
                return;
            }
        }
        if (packet && (ready & FVM_NET_STREAM_WRITE))
        {
            const size_t length = packet->size + (job->raw ? 0 : 1);
            const char *data = reinterpret_cast<const char *>(packet + 1);
            size_t count = 0;
            if (fvm_net_stream_write(socket, data + offset, length - offset, &count) < 0)
            {
                return;
            }
            offset += count;
            FVM_XmlSocketPacket *sent = 0;
            if (count || offset == length)
            {
                fvm_port_sync_lock(job->sync);
                // EN: Count only bytes accepted by the transport, not remote acknowledgements.
                // RU: Учесть только байты, принятые транспортом, а не подтверждения удалённой стороны.
                if (job->raw && count)
                {
                    job->pending -= count;
                    job->progress_dirty = true;
                }
                if (offset == length)
                {
                    sent = job->outgoing.pop();
                    offset = 0;
                }
                fvm_port_sync_unlock(job->sync);
            }
            std::free(sent);
        }
    }
}


/* EN: Resolve, connect and exchange bytes with no context access. Publish completion last.
 * RU: Разрешить адрес и передать байты без доступа к VM. Последним опубликовать завершение. */
void worker(void *opaque)
{
    FVM_XmlSocketJob *job = static_cast<FVM_XmlSocketJob *>(opaque);
    const FVM_NetControl control = {cancelled, job};
    FVM_NetSocket *socket = job->policy.master_port
        ? fvm_xml_socket_policy_open(job->host, job->port, job->destination, job->policy, &control)
        : fvm_net_open_controlled(job->host, job->port, FVM_NET_CONNECT_MS, FVM_NET_CONNECT_MS, &control);
    if (socket)
    {
        fvm_port_sync_lock(job->sync);
        job->connected = true;
        fvm_port_sync_unlock(job->sync);
        try
        {
            transfer(job, socket);
        }
        catch (const std::bad_alloc &)
        {
            /* The bounded exchange ends if memory for an incomplete frame runs out. */
        }
        fvm_net_close(socket);
    }
    fvm_port_sync_lock(job->sync);
    job->finished = true;
    fvm_port_sync_unlock(job->sync);
}
}


/* EN/RU: See xml_socket_job.hpp. / См. xml_socket_job.hpp. */
FVM_XmlSocketJob *fvm_xml_socket_job_start(const char *host, unsigned int port, const FVM_XmlSocketPolicyProbe &policy,
                                          bool raw)
{
    FVM_XmlSocketJob *job = new (std::nothrow) FVM_XmlSocketJob;
    if (!job)
    {
        return 0;
    }
    const size_t length = std::strlen(host);
    if (!length || length >= sizeof(job->host) || port < FVM_XML_SOCKET_FIRST_PORT || port > FVM_XML_SOCKET_LAST_PORT)
    {
        delete job;
        return 0;
    }
    std::memcpy(job->host, host, length + 1);
    std::sprintf(job->port, "%u", port);
    job->destination = port;
    job->policy = policy;
    job->raw = raw;
    job->sync = fvm_port_sync_create();
    if (job->sync)
    {
        job->thread = fvm_port_thread_start(worker, job);
        if (job->thread)
        {
            return job;
        }
        fvm_port_sync_destroy(job->sync);
    }
    delete job;
    return 0;
}


/* EN/RU: See xml_socket_job.hpp. / См. xml_socket_job.hpp. */
bool fvm_xml_socket_job_send(FVM_XmlSocketJob *job, const char *data, size_t size)
{
    FVM_XmlSocketPacket *packet = copy_packet(data, size);
    if (!packet)
    {
        return false;
    }
    fvm_port_sync_lock(job->sync);
    const bool queued = !job->cancelled && !job->finished && job->outgoing.push(packet);
    if (queued && job->raw)
    {
        job->pending += size;
        job->total += static_cast<double>(size);
    }
    fvm_port_sync_unlock(job->sync);
    if (!queued)
    {
        std::free(packet);
    }
    return queued;
}


/* EN/RU: See xml_socket_job.hpp. / См. xml_socket_job.hpp. */
bool fvm_xml_socket_job_progress(FVM_XmlSocketJob *job, bool consume, size_t &pending, double &total)
{
    if (consume)
    {
        if (!fvm_port_sync_try_lock(job->sync))
        {
            return false;
        }
    }
    else
    {
        fvm_port_sync_lock(job->sync);
    }
    const bool valid = job->raw && !job->cancelled && (!consume || job->progress_dirty);
    if (valid)
    {
        pending = job->pending;
        total = job->total;
        if (consume)
        {
            job->progress_dirty = false;
        }
    }
    fvm_port_sync_unlock(job->sync);
    return valid;
}


/* EN/RU: See xml_socket_job.hpp. / См. xml_socket_job.hpp. */
FVM_XmlSocketEvent fvm_xml_socket_job_next(FVM_XmlSocketJob *job, FVM_XmlSocketPacket **packet)
{
    *packet = 0;
    if (!fvm_port_sync_try_lock(job->sync))
    {
        return FVM_XML_SOCKET_IDLE;
    }
    FVM_XmlSocketEvent event = FVM_XML_SOCKET_IDLE;
    if (!job->cancelled)
    {
        if (!job->initial_delivered)
        {
            if (job->connected || job->finished)
            {
                job->initial_delivered = true;
                event = job->connected ? FVM_XML_SOCKET_CONNECTED : FVM_XML_SOCKET_FAILED;
            }
        }
        else if ((*packet = job->incoming.pop()))
        {
            event = FVM_XML_SOCKET_DATA;
        }
        else if (job->finished)
        {
            event = FVM_XML_SOCKET_CLOSED;
        }
    }
    fvm_port_sync_unlock(job->sync);
    return event;
}


/* EN/RU: See xml_socket_job.hpp. / См. xml_socket_job.hpp. */
void fvm_xml_socket_job_cancel(FVM_XmlSocketJob *job)
{
    fvm_port_sync_lock(job->sync);
    job->cancelled = true;
    fvm_port_sync_unlock(job->sync);
}


/* EN/RU: See xml_socket_job.hpp. / См. xml_socket_job.hpp. */
bool fvm_xml_socket_job_finished(FVM_XmlSocketJob *job)
{
    if (!fvm_port_sync_try_lock(job->sync))
    {
        return false;
    }
    const bool finished = job->finished;
    fvm_port_sync_unlock(job->sync);
    return finished;
}


/* EN/RU: See xml_socket_job.hpp. / См. xml_socket_job.hpp. */
void fvm_xml_socket_job_destroy(FVM_XmlSocketJob *job)
{
    fvm_port_thread_join(job->thread);
    fvm_port_sync_destroy(job->sync);
    delete job;
}
#endif
