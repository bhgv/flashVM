/* Copyright (c) 2026 bhgv
 * EN: Independent native RX/watch and TX workers; precise ACKs, bounded queues and no payload dispatch.
 * RU: Независимые native RX/watch и TX workers; precise ACKs, bounded queues, без payload dispatch.
 */
#include "internal.h"


/* EN: Notify a controller after a queue change, outside all control locks.
 * RU: Разбудить контроллер после изменения очереди вне мьютексов control. */
static void notify_controller(StyxBidirControl *control)
{
    void (*notify)(void) = __atomic_load_n(&control->notify, __ATOMIC_ACQUIRE);
    if (notify)
    {
        notify();
    }
}


/* EN/RU: See control.h. / См. control.h. */
void styxbidircontrolnotify(StyxBidirControl *control, void (*notify)(void))
{
    __atomic_store_n(&control->notify, notify, __ATOMIC_RELEASE);
    notify_controller(control);
}


/* EN/RU: See internal.h; mutex pins active tokens across nonwaiting native cancellation signals.
 * См. internal.h; mutex удерживает active tokens во время native cancellation. */
void controlend(StyxBidirControl *control, int reason)
{
    pthread_mutex_lock(&control->lock);
    if (!control->reason)
    {
        control->reason = reason;
    }
    for (unsigned i = 0; i < 2; i++)
    {
        if (control->active[i])
        {
            styxcancelrequest(control->active[i]);
        }
    }
    pthread_cond_broadcast(&control->changed);
    pthread_mutex_unlock(&control->lock);
    dvm_cancel_request(control->retired);
    notify_controller(control);
}


/* EN/RU: See internal.h; fresh single-operation tokens prevent stop racing token destruction/reuse.
 * См. internal.h; fresh token исключает гонку stop с destruction/reuse. */
int controlio(StyxBidirControl *control, unsigned worker, unsigned long long offset,
    void *bytes, size_t size, StyxTransfer *result)
{
    StyxCancel *cancel = styxcancelcreate();
    if (!cancel)
    {
        controlend(control, worker ? STYX_CONTROL_WRITE_FAILED : STYX_CONTROL_READ_FAILED);
        return 0;
    }
    pthread_mutex_lock(&control->lock);
    int live = !control->reason;
    if (live)
    {
        control->active[worker] = cancel;
    }
    pthread_mutex_unlock(&control->lock);
    if (live)
    {
        if (worker)
        {
            styxclientwritecancel(control->tx, offset, bytes, size, cancel, result);
        }
        else
        {
            styxclientreadwatch(control->rx, offset, bytes, size, cancel, result);
        }
        pthread_mutex_lock(&control->lock);
        control->active[worker] = NULL;
        pthread_mutex_unlock(&control->lock);
    }
    styxcancelfree(cancel);
    return live;
}


/* EN/RU: Copy one complete CRC-verified payload under bounded queue capacity; no application callback.
 * Скопировать одну CRC-verified payload в bounded queue, без application callback. */
static int publish(StyxBidirControl *control, const FVM_SRecord *record)
{
    pthread_mutex_lock(&control->lock);
    while (!control->reason && control->incoming.count == control->slots)
    {
        pthread_cond_wait(&control->changed, &control->lock);
    }
    int live = !control->reason;
    if (live)
    {
        unsigned slot = (control->incoming.first+control->incoming.count)%control->slots;
        if (record->size)
        {
            memcpy(control->incoming.bytes+slot*control->extent, record->payload, record->size);
        }
        control->incoming.sizes[slot] = record->size;
        control->incoming.tags[slot] = record->tag;
        control->incoming.count++;
        pthread_cond_broadcast(&control->changed);
    }
    pthread_mutex_unlock(&control->lock);
    if (live)
    {
        notify_controller(control);
    }
    return live;
}


/* EN/RU: See internal.h; idle input uses untimed native watch, fragmented/coalesced reads preserve records.
 * См. internal.h; idle input через untimed native watch, fragments/coalescing не меняют records. */
void *controlrecv(void *opaque)
{
    StyxBidirControl *control = opaque;
    FVM_SStream decoder;
    fvm_sstream_init(&decoder, control->decode, control->extent, control->limit);
    unsigned long long offset = 0;
    for (;;)
    {
        StyxTransfer result;
        if (!controlio(control, 0, offset, control->rx_batch, control->rx_capacity, &result))
        {
            break;
        }
        if (!result.success || !result.confirmed || result.uncertain || result.count > control->rx_capacity)
        {
            controlend(control, STYX_CONTROL_READ_FAILED);
            break;
        }
        if (!result.count)
        {
            controlend(control, decoder.filled ? STYX_CONTROL_PROTOCOL : STYX_CONTROL_EOF);
            break;
        }
        if (result.count > 0x7fffffffffffffffULL-offset)
        {
            controlend(control, STYX_CONTROL_PROTOCOL);
            break;
        }
        offset += result.count;
        size_t position = 0;
        while (position < result.count)
        {
            FVM_SRecord record;
            size_t used = 0;
            FVM_SResult status = fvm_sstream_push(&decoder, control->rx_batch + position,
                result.count - position, &record, &used);
            position += used;
            if (status == FVM_S_OK)
            {
                if (!publish(control, &record))
                {
                    return NULL;
                }
                fvm_sstream_reset(&decoder);
            }
            else if (status != FVM_S_MORE || !used)
            {
                controlend(control, STYX_CONTROL_PROTOCOL);
                return NULL;
            }
        }
    }
    return NULL;
}


/* EN: With the queue locked, copy the ready FIFO prefix to the write buffer. The first
 * record may already have head_prefix confirmed bytes. Return the actual batch length.
 * RU: Под замком очереди скопировать доступный префикс FIFO в буфер записи. У первой
 * записи уже могли подтвердиться head_prefix байтов. Вернуть фактический размер порции. */
static size_t pack_output(StyxBidirControl *control, size_t head_prefix)
{
    const ControlQueue *queue = &control->outgoing;
    size_t size = 0;
    for (unsigned index = 0; index < queue->count && size < control->tx_capacity; ++index)
    {
        unsigned slot = (queue->first + index) % control->slots;
        size_t remain = queue->sizes[slot] - head_prefix;
        size_t open = control->tx_capacity - size;
        size_t copy = remain < open ? remain : open;
        memcpy(control->tx_batch + size, queue->bytes + slot * control->extent + head_prefix, copy);
        size += copy;
        head_prefix = 0;
    }
    return size;
}


/* EN: Charge the confirmed byte count against the locked FIFO. Release complete records
 * and return the confirmed prefix length inside the next head, if any.
 * RU: Учесть подтверждённые байты под замком FIFO. Освободить полные записи
 * и вернуть длину подтверждённого префикса в следующей записи, если она есть. */
static size_t acknowledge_output(StyxBidirControl *control, size_t head_prefix, size_t count)
{
    ControlQueue *queue = &control->outgoing;
    while (count)
    {
        size_t remain = queue->sizes[queue->first] - head_prefix;
        if (count < remain)
        {
            return head_prefix + count;
        }
        count -= remain;
        head_prefix = 0;
        queue->first = (queue->first + 1) % control->slots;
        queue->count--;
    }
    return head_prefix;
}


/* EN/RU: See internal.h; one writer sends ready batches and advances only on a confirmed reply.
 * См. internal.h; один отправитель передаёт готовые порции и продвигается только по подтверждению. */
void *controltransmit(void *opaque)
{
    StyxBidirControl *control = opaque;
    unsigned long long offset = 0;
    size_t head_prefix = 0;
    for (;;)
    {
        pthread_mutex_lock(&control->lock);
        while (!control->reason && !control->outgoing.count)
        {
            pthread_cond_wait(&control->changed, &control->lock);
        }
        size_t size = control->reason ? 0 : pack_output(control, head_prefix);
        pthread_mutex_unlock(&control->lock);
        if (!size)
        {
            break;
        }
        StyxTransfer result;
        if (!controlio(control, 1, offset, control->tx_batch, size, &result))
        {
            return NULL;
        }
        if (!result.success || !result.confirmed || result.uncertain || !result.count ||
            result.count > size || result.count > 0x7fffffffffffffffULL - offset)
        {
            controlend(control, STYX_CONTROL_WRITE_FAILED);
            return NULL;
        }
        offset += result.count;
        pthread_mutex_lock(&control->lock);
        unsigned before = control->outgoing.count;
        head_prefix = acknowledge_output(control, head_prefix, result.count);
        int released = control->outgoing.count < before;
        if (released)
        {
            pthread_cond_broadcast(&control->changed);
        }
        pthread_mutex_unlock(&control->lock);
        if (released)
        {
            notify_controller(control);
        }
    }
    return NULL;
}
