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


/* EN: Remove an unpaired operation under the registry lock and record abandonment.
 * RU: Снять операцию без пары под замком реестра и учесть отмену. */
static void abandon_waiter(StyxRpcNamedEndpoint *endpoint)
{
    unlink_waiter(endpoint->channel, endpoint);
    endpoint->pending = 0;
    if (endpoint->registry->diagnostics_enabled)
    {
        diagnostic_add(&endpoint->registry->diagnostics.abandoned, 1);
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


/* EN: Publish readiness under the registry lock and signal the file owner.
 * RU: Опубликовать готовность под замком реестра и разбудить владельца файла. */
static void ready(StyxRpcNamedEndpoint *endpoint)
{
    endpoint->ready = 1;
    if (endpoint->wake)
    {
        endpoint->wake(endpoint->wake_state);
    }
}


/* EN: Admit one writer to the vacant tail slot and release its wait.
 * RU: Поместить запись в свободный слот хвоста и завершить ожидание писателя. */
static void buffer_write(NamedChannel *channel, StyxRpcNamedEndpoint *writer)
{
    unsigned tail = (channel->first + channel->count) % channel->slots;
    diagnostic_transfer(writer, 1, writer->frame.length);
    move_frame(&channel->queue[tail], &writer->frame);
    ++channel->count;
    writer->pending = 0;
    ready(writer);
}


/* EN: Take the oldest frame, then give the freed slot to the oldest waiting writer.
 * RU: Извлечь старейший кадр и отдать освободившийся слот старейшему писателю. */
static void buffer_read(NamedChannel *channel, StyxRpcNamedEndpoint *reader)
{
    move_frame(&reader->frame, &channel->queue[channel->first]);
    diagnostic_transfer(reader, 0, reader->frame.length);
    channel->first = (channel->first + 1) % channel->slots;
    --channel->count;
    ready(reader);
    StyxRpcNamedEndpoint *writer = channel->head;
    if (writer)
    {
        unlink_waiter(channel, writer);
        buffer_write(channel, writer);
    }
}


/* EN: Pin live fields of a validated unified frame; the previous descriptor
 * schemas share the same bodies, so reuse the existing lease validator.
 * RU: Удержать живые поля проверенной S-записи через существующую проверку дескрипторов. */
static int pin_record(NamedCells *cells, const FVM_SUnified *view, NamedCellPins *pins)
{
    if (view->tag == STYXRPC_SRECORD_SEQUENCE)
    {
        FVM_SUnified child;
        for (size_t offset = 0; offset < view->body_size; offset += child.size)
        {
            if (fvm_sunified_read(view->body + offset, view->body_size - offset,
                STYXRPC_NAMED_MAX, &child) != FVM_S_OK || !pin_record(cells, &child, pins))
            {
                return 0;
            }
        }
        return 1;
    }
    if (view->tag == STYXRPC_SRECORD_VECTOR || view->tag == STYXRPC_SRECORD_STRUCTURE)
    {
        unsigned char *legacy;
        size_t size;
        if (!styxrpc_named_srecord_unpack_container(view->wire, view->size, &legacy, &size))
        {
            return 0;
        }
        int ok = styxrpc_cells_pin_frame(cells, legacy, size, pins);
        free(legacy);
        return ok;
    }
    if (view->tag != STYXRPC_NAMED_CELL_REF && view->tag != STYXRPC_NAMED_VECTOR &&
        view->tag != STYXRPC_NAMED_STRUCTURED)
    {
        return 1;
    }
    size_t size = view->body_size + 1U;
    unsigned char *legacy = malloc(size);
    if (!legacy)
    {
        return 0;
    }
    legacy[0] = (unsigned char)view->tag;
    memcpy(legacy + 1, view->body, view->body_size);
    int ok = styxrpc_cells_pin_frame(cells, legacy, size, pins);
    free(legacy);
    return ok;
}


/* EN: Let a fresh fid hold the cells of a checked named record independently.
 * RU: Удержать ячейки проверенной записи имён отдельно на новом fid. */
static int hold_record(StyxRpcNamedEndpoint *endpoint)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    FVM_SUnified record;
    int accepted = 0;
    if (styxrpc_named_srecord_read(endpoint->frame.body, endpoint->frame.length, &record))
    {
        pthread_mutex_lock(&registry->lock);
        accepted = pin_record(&registry->cells, &record, &endpoint->frame.pins);
        if (accepted)
        {
            free(endpoint->frame.body);
            endpoint->frame.body = NULL;
            endpoint->frame.length = 0;
            endpoint->held_record = 1;
        }
        else
        {
            release_frame(&registry->cells, &endpoint->frame);
        }
        pthread_mutex_unlock(&registry->lock);
    }
    return accepted;
}


/* EN: Validate the staged request and move it or queue its fid. A send owns its
 * pins from admission through cancellation, buffering or transfer to a reader.
 * RU: Проверить запрос и передать его либо поставить fid в очередь. Запись
 * удерживает ссылки с допуска до отмены, записи в буфер или передачи читателю. */
static int pair_or_wait(StyxRpcNamedEndpoint *endpoint, unsigned operation)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    const int write = operation == STYXRPC_NAMED_WRITE;
    NamedChannel *channel = endpoint->channel;
    FVM_SUnified view;
    if (write && !styxrpc_named_srecord_read(endpoint->frame.body, endpoint->frame.length, &view))
    {
        return 0;
    }
    pthread_mutex_lock(&registry->lock);
    NamedCellPins pins = {0};
    if (write && !pin_record(&registry->cells, &view, &pins))
    {
        styxrpc_cells_unpin(&registry->cells, &pins);
        pthread_mutex_unlock(&registry->lock);
        return 0;
    }
    styxrpc_cells_unpin(&registry->cells, &endpoint->frame.pins);
    endpoint->frame.pins = pins;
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
        diagnostic_transfer(writer, 1, reader->frame.length);
        diagnostic_transfer(reader, 0, reader->frame.length);
        peer->pending = 0;
        ready(writer);
        ready(reader);
    }
    else if (write && channel->count < channel->slots)
    {
        buffer_write(channel, endpoint);
    }
    else
    {
        endpoint->pending = operation;
        if (registry->diagnostics_enabled)
        {
            endpoint->wait_since = diagnostic_now();
        }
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
