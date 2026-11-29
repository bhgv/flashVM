/* Copyright (c) 2026 bhgv
 * EN: Transfer each accepted frame and its live cell pins under the registry lock.
 * RU: Передача принятых кадров и удержаний ячеек под блокировкой реестра.
 */


/* EN: Remove endpoint from its channel's queue under the registry lock.
 * RU: Удалить endpoint из очереди канала под блокировкой реестра. */
static void unlink_waiter(NamedChannel *channel, StyxRpcNamedEndpoint *endpoint)
{
    StyxRpcNamedEndpoint *previous = NULL, *current = channel->head;
    while (current && current != endpoint)
    {
        previous = current;
        current = current->next;
    }
    if (current)
    {
        if (previous)
        {
            previous->next = current->next;
        }
        else
        {
            channel->head = current->next;
        }
        if (channel->tail == current)
        {
            channel->tail = previous;
        }
    }
}


/* EN: Consume a frame and release its cell pins under the registry lock.
 * RU: Освободить кадр и удерживаемые ячейки под блокировкой реестра. */
static void release_frame(NamedCells *cells, NamedFrame *frame)
{
    styxrpc_cells_unpin(cells, &frame->pins);
    free(frame->body);
    *frame = (NamedFrame){0};
}


/* EN: Transfer this frame and all its pins to an empty owner under the lock.
 * RU: Передать кадр и удерживаемые ячейки пустому владельцу под блокировкой. */
static void move_frame(NamedFrame *destination, NamedFrame *source)
{
    *destination = *source;
    *source = (NamedFrame){0};
}


/* EN: Admit one writer to the vacant tail slot and release its wait.
 * RU: Поместить запись в свободный слот хвоста и завершить ожидание писателя. */
static void buffer_write(NamedChannel *channel, StyxRpcNamedEndpoint *writer)
{
    unsigned tail = (channel->first + channel->count) % channel->slots;
    move_frame(&channel->queue[tail], &writer->frame);
    ++channel->count;
    writer->pending = 0;
    writer->ready = 1;
}


/* EN: Take the oldest frame, then give the freed slot to the oldest waiting writer.
 * RU: Извлечь старейший кадр и отдать освободившийся слот старейшему писателю. */
static void buffer_read(NamedChannel *channel, StyxRpcNamedEndpoint *reader)
{
    move_frame(&reader->frame, &channel->queue[channel->first]);
    channel->first = (channel->first + 1) % channel->slots;
    --channel->count;
    reader->ready = 1;
    StyxRpcNamedEndpoint *writer = channel->head;
    if (writer)
    {
        unlink_waiter(channel, writer);
        buffer_write(channel, writer);
    }
}


/* EN: Validate the staged request and move it or queue its fid. A send owns its
 * pins from admission through cancellation, buffering or transfer to a reader.
 * RU: Проверить запрос и передать его либо поставить fid в очередь. Запись
 * удерживает ссылки с допуска до отмены, записи в буфер или передачи читателю. */
static int pair_or_wait(StyxRpcNamedEndpoint *endpoint, unsigned operation)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    const int write = operation == STYXRPC_NAMED_WRITE;
    pthread_mutex_lock(&registry->lock);
    NamedCellPins pins = {0};
    if (write && !styxrpc_cells_pin_frame(&registry->cells, endpoint->frame.body, endpoint->frame.length, &pins))
    {
        pthread_mutex_unlock(&registry->lock);
        return 0;
    }
    styxrpc_cells_unpin(&registry->cells, &endpoint->frame.pins);
    endpoint->frame.pins = pins;
    NamedChannel *channel = endpoint->channel;
    StyxRpcNamedEndpoint *peer = channel->head;
    if (!write && channel->count)
    {
        buffer_read(channel, endpoint);
    }
    else if (peer && peer->pending != operation)
    {
        StyxRpcNamedEndpoint *writer = write ? endpoint : peer;
        StyxRpcNamedEndpoint *reader = write ? peer : endpoint;
        unlink_waiter(channel, peer);
        move_frame(&reader->frame, &writer->frame);
        peer->pending = 0;
        writer->ready = 1;
        reader->ready = 1;
    }
    else if (write && channel->count < channel->slots)
    {
        buffer_write(channel, endpoint);
    }
    else
    {
        endpoint->pending = operation;
        endpoint->next = NULL;
        if (channel->tail)
        {
            channel->tail->next = endpoint;
        }
        else
        {
            channel->head = endpoint;
        }
        channel->tail = endpoint;
    }
    pthread_mutex_unlock(&registry->lock);
    return 1;
}
