/* Copyright (c) 2026 bhgv
 * EN: Dispatch complete node requests to the exact Limbo owner fid.
 * RU: Передавать полные запросы к узлам точному fid владельца Limbo.
 */
#include "exec_private.h"
#include "../vfs/cancel.h"
#include "styxrpc/named_channel.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/* EN: Encode a local mailbox count in big-endian order.
 * RU: Записать счётчик локальной очереди старшим байтом вперёд. */
static void put(unsigned char *bytes, uint32_t value)
{
    for (size_t i = DVM_EXEC_WORD; i; --i)
    {
        bytes[i - 1] = (unsigned char)value;
        value >>= 8;
    }
}


/* EN: Read a full local mailbox word in big-endian order.
 * RU: Прочитать целое слово локальной очереди старшим байтом вперёд. */
static uint32_t get(const unsigned char *bytes)
{
    uint32_t value = 0;
    for (size_t i = 0; i < DVM_EXEC_WORD; ++i)
    {
        value = (value << 8) | bytes[i];
    }
    return value;
}


/* EN: Find one active exact spelling while holding the broker lock.
 * RU: Найти одно активное точное имя под блокировкой брокера. */
static ExecOwner *find(DvmExecBroker *broker, const char *absolute, uint64_t layer)
{
    for (ExecOwner *owner = broker->owners; owner; owner = owner->next)
    {
        if ((!layer || owner->layer == layer) && !strcmp(owner->path, absolute))
        {
            return owner;
        }
    }
    return NULL;
}


/* EN: Find the exact marker ID while the broker lock pins the owners.
 * RU: Найти точный ID метки, пока блокировка брокера удерживает владельцев. */
static ExecOwner *find_marker(DvmExecBroker *broker, uint32_t marker)
{
    for (ExecOwner *owner = broker->owners; owner; owner = owner->next)
    {
        if (owner->marker == marker)
        {
            return owner;
        }
    }
    return NULL;
}


/* EN/RU: See exec_private.h. / См. exec_private.h. */
int dvm_exec_active(DvmExecBroker *broker, uint32_t marker)
{
    pthread_mutex_lock(&broker->lock);
    int active = !broker->stopped && find_marker(broker, marker);
    pthread_mutex_unlock(&broker->lock);
    return active;
}


/* EN: Wait for mailbox progress until deadline; permit a cancellation sample after
 * a short slice when cancel is present. The caller holds the mailbox mutex.
 * RU: Ждать изменения очереди до deadline; при cancel дать проверить отмену
 * после короткого такта. Вызывающий удерживает мьютекс очереди. */
static int wait_change(DvmExecBroker *broker, const struct timespec *deadline, DVM_Cancel *cancel)
{
    struct timespec slice;
    if (cancel && !clock_gettime(CLOCK_MONOTONIC, &slice))
    {
        slice.tv_nsec += DVM_EXEC_CANCEL_POLL_NS;
        if (slice.tv_nsec >= 1000000000L)
        {
            slice.tv_nsec -= 1000000000L;
            ++slice.tv_sec;
        }
        if (slice.tv_sec < deadline->tv_sec ||
            (slice.tv_sec == deadline->tv_sec && slice.tv_nsec < deadline->tv_nsec))
        {
            int status = pthread_cond_timedwait(&broker->changed, &broker->lock, &slice);
            return !status || status == ETIMEDOUT;
        }
    }
    return !pthread_cond_timedwait(&broker->changed, &broker->lock, deadline);
}


/* EN/RU: See exec_private.h. / См. exec_private.h. */
NodeOutcome dvm_exec_transfer(DvmExecBroker *broker, uint32_t marker, NodeOperation operation,
    uint64_t offset, const void *input, void *output, size_t size, size_t *used)
{
    DVM_Cancel *cancel = dvm_cancel_current();
    struct timespec deadline;
    if (!marker || size > STYXRPC_NODE_BUFFER_MAX || clock_gettime(CLOCK_MONOTONIC, &deadline))
    {
        return DVM_NODE_REFUSED;
    }
    deadline.tv_sec += DVM_EXEC_DEADLINE_SECONDS;
    pthread_mutex_lock(&broker->lock);
    ExecOwner *owner = find_marker(broker, marker);
    while (owner && owner->job && !broker->stopped)
    {
        if (dvm_cancel_requested(cancel) || !wait_change(broker, &deadline, cancel))
        {
            pthread_mutex_unlock(&broker->lock);
            return dvm_cancel_requested(cancel) ? DVM_NODE_CANCELLED : DVM_NODE_REFUSED;
        }
        owner = find_marker(broker, marker);
    }
    int cancelled = dvm_cancel_requested(cancel);
    if (cancelled || !owner || broker->stopped || broker->ticket == UINT32_MAX)
    {
        pthread_mutex_unlock(&broker->lock);
        return cancelled ? DVM_NODE_CANCELLED : DVM_NODE_REFUSED;
    }
    ExecJob job = {.owner = owner, .cancel = cancel, .input = input, .output = output, .operation = operation,
        .offset = offset, .size = size, .ticket = ++broker->ticket};
    owner->job = &job;
    while (!job.answered && job.owner && !broker->stopped)
    {
        if (dvm_cancel_requested(cancel) || !wait_change(broker, &deadline, cancel))
        {
            break;
        }
    }
    if (job.owner)
    {
        job.owner->job = NULL;
    }
    *used = job.used;
    pthread_cond_broadcast(&broker->changed);
    pthread_mutex_unlock(&broker->lock);
    if (job.answered)
    {
        return job.accepted ? DVM_NODE_ACCEPTED : DVM_NODE_REFUSED;
    }
    if (dvm_cancel_requested(cancel))
    {
        return job.taken ? DVM_NODE_CANCELLED_UNCONFIRMED : DVM_NODE_CANCELLED;
    }
    return job.taken ? DVM_NODE_UNCONFIRMED : DVM_NODE_REFUSED;
}


/* EN/RU: See exec_private.h. / См. exec_private.h. */
int dvm_exec_invoke(void *context, const char *path, void *bytes, size_t size, size_t *used)
{
    DvmExecBroker *broker = context;
    char absolute[STYXRPC_NODE_PATH_MAX + 2];
    absolute[0] = '/';
    strcpy(absolute + 1, path);
    if (!styxrpc_named_path(absolute))
    {
        return 0;
    }
    pthread_mutex_lock(&broker->lock);
    ExecOwner *owner = find(broker, absolute, 0);
    int published = !broker->stopped && owner && (owner->mode & FVM_ACCESS_EXEC);
    pthread_mutex_unlock(&broker->lock);
    uint64_t layer = published ? dvm_exec_layer(broker, absolute) : 0;
    if (!layer)
    {
        return 0;
    }
    pthread_mutex_lock(&broker->lock);
    owner = find(broker, absolute, layer);
    uint32_t marker = owner ? owner->marker : 0;
    pthread_mutex_unlock(&broker->lock);
    return dvm_exec_transfer(broker, marker, DVM_NODE_EXEC, 0, bytes, bytes, size, used) == DVM_NODE_ACCEPTED;
}


/* EN/RU: See exec_private.h. / См. exec_private.h. */
FVM_Result dvm_exec_recv(void *state, void *buffer, size_t size, size_t *used)
{
    ExecOwner *owner = state;
    DvmExecBroker *broker = owner->broker;
    unsigned char *bytes = buffer;
    FVM_Result status = FVM_OK;
    *used = 0;
    pthread_mutex_lock(&broker->lock);
    ExecJob *job = owner->job;
    size_t header = owner->extended ? DVM_NODE_HEADER : DVM_EXEC_HEADER;
    if (owner->positioned)
    {
        header = DVM_NODE_AT_HEADER;
    }
    if (!owner->layer || owner->retired || broker->stopped)
    {
        status = FVM_ERROR;
    }
    else if (job && !job->taken && !dvm_cancel_requested(job->cancel))
    {
        if (size < header + job->size)
        {
            status = FVM_INVALID_ARGUMENT;
        }
        else
        {
            put(bytes, job->ticket);
            put(bytes + DVM_EXEC_WORD, (uint32_t)job->size);
            if (owner->extended)
            {
                put(bytes + DVM_EXEC_HEADER, job->operation);
            }
            if (owner->positioned)
            {
                put(bytes + DVM_NODE_HEADER, (uint32_t)(job->offset >> 32));
                put(bytes + DVM_NODE_HEADER + DVM_EXEC_WORD, (uint32_t)job->offset);
            }
            if (job->size)
            {
                if (job->operation == DVM_NODE_READ)
                {
                    memset(bytes + header, 0, job->size);
                }
                else
                {
                    memcpy(bytes + header, job->input, job->size);
                }
            }
            *used = header + job->size;
            job->taken = 1;
        }
    }
    pthread_mutex_unlock(&broker->lock);
    return status;
}


/* EN: Publish a registration from one complete counted local write.
 * RU: Опубликовать регистрацию из одной полной локальной записи с длиной. */
static FVM_Result register_owner(ExecOwner *owner, const unsigned char *bytes, size_t size)
{
    owner->extended = size && bytes[0] == 0;
    owner->mode = FVM_ACCESS_EXEC;
    owner->positioned = 0;
    owner->length = 0;
    if (owner->extended)
    {
        if (size < 3 || !(bytes[1] & FVM_ACCESS_MASK) ||
            (bytes[1] & ~(FVM_ACCESS_MASK | DVM_NODE_AT_MODE)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        owner->mode = bytes[1] & FVM_ACCESS_MASK;
        owner->positioned = (bytes[1] & DVM_NODE_AT_MODE) != 0;
        bytes += 2;
        size -= 2;
        if (owner->positioned)
        {
            if (size <= 2 * DVM_EXEC_WORD)
            {
                return FVM_INVALID_ARGUMENT;
            }
            owner->length = ((uint64_t)get(bytes) << 32) | get(bytes + DVM_EXEC_WORD);
            if (owner->length > STYXRPC_NODE_OFFSET_MAX)
            {
                return FVM_INVALID_ARGUMENT;
            }
            bytes += 2 * DVM_EXEC_WORD;
            size -= 2 * DVM_EXEC_WORD;
        }
    }
    char path[STYXRPC_NODE_PATH_MAX + 2];
    if (!size || size >= sizeof(path) || memchr(bytes, 0, size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    memcpy(path, bytes, size);
    path[size] = 0;
    DvmExecBroker *broker = owner->broker;
    if (!dvm_exec_claim(owner, path))
    {
        return FVM_ERROR;
    }
    pthread_mutex_lock(&broker->lock);
    if (broker->stopped)
    {
        pthread_mutex_unlock(&broker->lock);
        return FVM_ERROR;
    }
    owner->next = broker->owners;
    broker->owners = owner;
    pthread_mutex_unlock(&broker->lock);
    return FVM_OK;
}


/* EN: Unlink the exact registration and wake its pending job without freeing the fd.
 * RU: Снять точную регистрацию и разбудить ожидающий запрос, сохраняя fd. */
static void retire_owner(ExecOwner *owner)
{
    DvmExecBroker *broker = owner->broker;
    if (owner->layer && !owner->retired)
    {
        owner->retired = 1;
        pthread_mutex_lock(&broker->lock);
        ExecOwner **link = &broker->owners;
        while (*link && *link != owner)
        {
            link = &(*link)->next;
        }
        if (*link)
        {
            *link = owner->next;
        }
        if (owner->job)
        {
            owner->job->owner = NULL;
            pthread_cond_broadcast(&broker->changed);
        }
        int unclaim = !broker->stopped && dvm_namespace_retain(broker->group);
        pthread_mutex_unlock(&broker->lock);
        if (unclaim)
        {
            dvm_exec_unclaim(owner);
            dvm_namespace_release(broker->group);
        }
    }
}


/* EN/RU: See exec_private.h. / См. exec_private.h. */
FVM_Result dvm_exec_answer(void *state, const void *buffer, size_t size)
{
    ExecOwner *owner = state;
    if (!owner->layer)
    {
        return register_owner(owner, buffer, size);
    }
    if (size < DVM_EXEC_HEADER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned char *bytes = buffer;
    uint32_t ticket = get(bytes);
    uint32_t count = get(bytes + DVM_EXEC_WORD);
    size_t body = size - DVM_EXEC_HEADER;
    /* Ticket zero is reserved for owner-local withdrawal. / Нулевой билет снимает публикацию. */
    if (!ticket && !count && !body)
    {
        retire_owner(owner);
        return FVM_OK;
    }
    if (owner->retired)
    {
        return FVM_NOT_FOUND;
    }
    DvmExecBroker *broker = owner->broker;
    pthread_mutex_lock(&broker->lock);
    ExecJob *job = owner->job;
    if (!job || !job->taken || job->answered || job->ticket != ticket ||
        dvm_cancel_requested(job->cancel) || broker->stopped)
    {
        pthread_mutex_unlock(&broker->lock);
        return FVM_NOT_FOUND;
    }
    int accepted = count != DVM_EXEC_REFUSE;
    size_t expected = accepted && job->operation != DVM_NODE_WRITE ? count : 0;
    if (body != expected || (accepted && count > job->size))
    {
        pthread_mutex_unlock(&broker->lock);
        return FVM_INVALID_ARGUMENT;
    }
    if (body)
    {
        memcpy(job->output, bytes + DVM_EXEC_HEADER, body);
    }
    job->used = accepted ? count : 0;
    job->accepted = accepted;
    job->answered = 1;
    pthread_cond_broadcast(&broker->changed);
    pthread_mutex_unlock(&broker->lock);
    return FVM_OK;
}


/* EN/RU: See exec_private.h. / См. exec_private.h. */
void dvm_exec_close_owner(void *state)
{
    ExecOwner *owner = state;
    retire_owner(owner);
    free(owner);
}
