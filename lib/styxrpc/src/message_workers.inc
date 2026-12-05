/* Copyright (c) 2026 bhgv
 * EN: Move blocking Styx I/O off the message and guest dispatcher.
 * RU: Вынести ожидание Styx из диспетчера сообщений и гостевого кода.
 */
struct MessageWorkers
{
    ClientMessagePort *opened; /* Borrowed through both joins. */
    pthread_mutex_t lock;      /* Protects the two copied slots and shutdown state. */
    pthread_cond_t changed;    /* Signals slot transitions and retirement. */
    pthread_t reader, writer;  /* Independent native I/O owners for the two directions. */
    StyxCancel *read_cancel, *write_cancel; /* Borrowed by close during each in-flight request. */
    void (*notify)(void *);     /* Wake the message owner, without dispatching callbacks. */
    void *state;              /* Borrowed until close. */
    size_t input_size;         /* Bytes published by the reader. */
    size_t output_size;        /* Bytes owned by the writer until the write completes. */
    int reading, writing;     /* Which threads were started and need a join. */
    int stopping, failed;     /* Sticky terminal states under lock. */
    unsigned char output[2U * MESSAGE_FRAME_MAX]; /* Private detached wire output. */
    unsigned char input[];    /* Private detached wire input, opened->recv_capacity bytes. */
};



/* EN: Publish one copied wire fragment per wake. The adapter pins state until join.
 * RU: Публиковать одну копию фрагмента за сигнал. Адаптер удерживает state до join. */
static void *read_messages(void *state)
{
    MessageWorkers *workers = state;
    ClientMessagePort *opened = workers->opened;
    pthread_mutex_lock(&workers->lock);
    while (!workers->stopping && !workers->failed)
    {
        if (workers->input_size)
        {
            pthread_cond_wait(&workers->changed, &workers->lock);
            continue;
        }
        StyxTransfer part = {0};
        StyxCancel *cancel = styxcancelcreate();
        workers->read_cancel = cancel;
        pthread_mutex_unlock(&workers->lock);
        if (cancel && opened->read_offset < MESSAGE_WAIT_OFFSET)
        {
            styxclientreadwatch(opened->file, MESSAGE_WAIT_OFFSET + opened->read_offset,
                workers->input, opened->recv_capacity, cancel, &part);
        }
        pthread_mutex_lock(&workers->lock);
        workers->read_cancel = NULL;
        styxcancelfree(cancel);
        if (!workers->stopping)
        {
            if (styxrpc_vfs_transfer_outcome(&part, opened->recv_capacity) == STYXRPC_IO_OK && part.count)
            {
                opened->read_offset += part.count;
                workers->input_size = part.count;
            }
            else
            {
                workers->failed = 1;
                pthread_cond_broadcast(&workers->changed);
            }
            workers->notify(workers->state);
        }
    }
    pthread_mutex_unlock(&workers->lock);
    return NULL;
}



/* EN: Write the pinned slot in confirmed chunks. Return zero on cancellation or error.
 * RU: Записать закреплённый слот подтверждёнными порциями. Вернуть ноль при отмене или ошибке. */
static int write_batch(MessageWorkers *workers, size_t count)
{
    ClientMessagePort *opened = workers->opened;
    size_t done = 0;
    while (done < count)
    {
        StyxTransfer part;
        StyxCancel *cancel = styxcancelcreate();
        if (!cancel)
        {
            return 0;
        }
        pthread_mutex_lock(&workers->lock);
        if (workers->stopping || workers->failed)
        {
            pthread_mutex_unlock(&workers->lock);
            styxcancelfree(cancel);
            return 0;
        }
        workers->write_cancel = cancel;
        pthread_mutex_unlock(&workers->lock);
        styxclientwritecancel(opened->file, opened->write_offset, workers->output + done,
            count - done, cancel, &part);
        pthread_mutex_lock(&workers->lock);
        workers->write_cancel = NULL;
        pthread_mutex_unlock(&workers->lock);
        styxcancelfree(cancel);
        if (styxrpc_vfs_transfer_outcome(&part, count - done) != STYXRPC_IO_OK || !part.count)
        {
            return 0;
        }
        opened->write_offset += part.count;
        done += part.count;
    }
    return 1;
}



/* EN: Sleep until the owner submits an output slot. State remains borrowed through join.
 * RU: Спать до постановки выходного слота. State заимствовано до join. */
static void *write_messages(void *state)
{
    MessageWorkers *workers = state;
    pthread_mutex_lock(&workers->lock);
    while (!workers->stopping && !workers->failed)
    {
        if (!workers->output_size)
        {
            pthread_cond_wait(&workers->changed, &workers->lock);
            continue;
        }
        size_t count = workers->output_size;
        pthread_mutex_unlock(&workers->lock);
        int good = write_batch(workers, count);
        pthread_mutex_lock(&workers->lock);
        workers->output_size = 0;
        if (!workers->stopping)
        {
            if (!good)
            {
                workers->failed = 1;
                pthread_cond_broadcast(&workers->changed);
            }
            workers->notify(workers->state);
        }
    }
    pthread_mutex_unlock(&workers->lock);
    return NULL;
}



/* EN: Cancel both directions, join the active threads and consume workers.
 * RU: Отменить оба направления, дождаться запущенных потоков и освободить workers. */
static void stop_workers(MessageWorkers *workers)
{
    if (!workers)
    {
        return;
    }
    pthread_mutex_lock(&workers->lock);
    workers->stopping = 1;
    styxcancelrequest(workers->read_cancel);
    styxcancelrequest(workers->write_cancel);
    pthread_cond_broadcast(&workers->changed);
    pthread_mutex_unlock(&workers->lock);
    if (workers->reading)
    {
        pthread_join(workers->reader, NULL);
    }
    if (workers->writing)
    {
        pthread_join(workers->writer, NULL);
    }
    pthread_cond_destroy(&workers->changed);
    pthread_mutex_destroy(&workers->lock);
    free(workers);
}

/* EN/RU: See messages.h. / См. messages.h. */
StyxRpcStatus styxrpc_messages_evented(StyxRpcMessagePort *port, void (*notify)(void *), void *state)
{
    if (!port || !port->client || port->failed || !notify)
    {
        return STYXRPC_INVALID;
    }
    ClientMessagePort *opened = (ClientMessagePort *)port;
    if (opened->pumping || opened->workers || !styxclientwatchable(opened->session) ||
        opened->recv_capacity > SIZE_MAX - sizeof(MessageWorkers))
    {
        return STYXRPC_INVALID;
    }
    MessageWorkers *workers = calloc(1, sizeof(*workers) + opened->recv_capacity);
    if (!workers)
    {
        return STYXRPC_INVALID;
    }
    if (pthread_mutex_init(&workers->lock, NULL))
    {
        free(workers);
        return STYXRPC_INVALID;
    }
    if (pthread_cond_init(&workers->changed, NULL))
    {
        pthread_mutex_destroy(&workers->lock);
        free(workers);
        return STYXRPC_INVALID;
    }
    workers->opened = opened;
    workers->notify = notify;
    workers->state = state;
    workers->reading = pthread_create(&workers->reader, NULL, read_messages, workers) == 0;
    workers->writing = workers->reading && pthread_create(&workers->writer, NULL, write_messages, workers) == 0;
    if (!workers->writing)
    {
        stop_workers(workers);
        return STYXRPC_INVALID;
    }
    opened->workers = workers;
    return STYXRPC_OK;
}



/* EN: Move queued bytes into an empty native slot. Owner only, no transport wait.
 * RU: Передать очередь в свободный нативный слот. Только владелец, без ожидания транспорта. */
static StyxRpcStatus queue_output(ClientMessagePort *opened)
{
    StyxRpcMessagePort *port = &opened->port;
    MessageWorkers *workers = opened->workers;
    pthread_mutex_lock(&workers->lock);
    StyxRpcStatus status = workers->failed ? STYXRPC_INVALID : STYXRPC_OK;
    if (!workers->failed && port->output_size)
    {
        status = STYXRPC_MORE;
        if (!workers->output_size)
        {
            workers->output_size = port->output_size;
            memcpy(workers->output, port->output, workers->output_size);
            styxrpc_message_drain(port, workers->output_size);
            pthread_cond_broadcast(&workers->changed);
            status = STYXRPC_OK;
        }
    }
    pthread_mutex_unlock(&workers->lock);
    return status;
}



/* EN: Deliver the ready fragment on its message owner and hand off any replies.
 * RU: Доставить готовый фрагмент у владельца порта и передать ответы потоку записи. */
static StyxRpcStatus pump_ready(ClientMessagePort *opened)
{
    MessageWorkers *workers = opened->workers;
    pthread_mutex_lock(&workers->lock);
    size_t got = workers->input_size;
    if (got)
    {
        memcpy(opened->recv_bytes, workers->input, got);
        workers->input_size = 0;
        pthread_cond_broadcast(&workers->changed);
    }
    pthread_mutex_unlock(&workers->lock);
    int delivered = 0;
    if ((got && !styxrpc_message_feed(&opened->port, opened->recv_bytes, got, &delivered)) ||
        queue_output(opened) == STYXRPC_INVALID)
    {
        return STYXRPC_INVALID;
    }
    return delivered ? STYXRPC_OK : STYXRPC_MORE;
}
