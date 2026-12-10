/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exchange copied values and retained native resources on channels.
 * RU: Обмениваться копиями значений и удерживаемыми ресурсами через каналы.
 */


/* [GC:] EN: Send value to channel. A top-level Ref attaches a local cell
 * on a native queue. Ordinary objects travel as copied graphs.
 * RU: Отправить value в channel. Прямая Ref удерживает ячейку локальной
 * очереди. Обычные объекты передаются копиями графов. */
extern "C" FVM_Result
fvm_channel_send_value(FVM_Context *context, FVM_Channel *channel, const FVM_Value *value, int blocking)
{
    int file = 0;
    if (!context || !channel || !value || context->destroying)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fvm_validate_value(context, value) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_channel_is_stream(channel, &file);
    if (!file && value->type != FVM_VALUE_OBJECT && !value->metatable)
    {
        FVM_Result result = fvm_channel_send_primitive(channel, value, blocking);
        if (result == FVM_ERROR)
        {
            int closed = 0;
            fvm_channel_is_closed(channel, &closed);
            fvm_resource_fault(context,
                               closed ? FVM_RESOURCE_CLOSED : FVM_RESOURCE_FAILURE,
                               fvm_channel_identity(channel),
                               "channel.send",
                               0);
            fvm_debug_resource_error(context, fvm_channel_identity(channel), "channel.send", 0);
        }
        return result;
    }
    Packet *packet = new (std::nothrow) Packet;
    if (!packet)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result;
    const bool native_queue = !file && !fvm_channel_remote_address(channel);
    if (native_queue && fvm_is_variable_ref(value))
    {
        result = fvm_local_ref_export(context, value->object, &packet->cell);
    }
    else
    {
        ResourceScope scope(context, file ? 0 : packet);
        result = native_queue ? fvm_local_snapshot(context, value, &packet->data, &packet->size, false) :
            fvm_value_serialize(context, value, &packet->data, &packet->size);
    }
    if (result == FVM_OK)
    {
        if (file)
        {
            do
            {
                result = fvm_channel_stream_send(context, channel, packet->data, packet->size);
                if (result != FVM_NOT_FOUND || !blocking)
                {
                    break;
                }
                int stop = 0;
                if (context->worker)
                {
                    fvm_worker_stop_requested(context->worker, &stop);
                }
                if (stop)
                {
                    result = FVM_ERROR;
                    break;
                }
                fvm_port_thread_sleep_us(1000);
            } while (true);
        }
        else
        {
            result = register_packet(packet, channel);
            if (result == FVM_OK)
            {
                result = fvm_channel_packet_send(channel, packet, release, retain_packet, blocking);
            }
        }
    }
    if (file || result != FVM_OK)
    {
        delete packet;
    }
    if (result == FVM_ERROR)
    {
        int closed = 0;
        if (!fvm_channel_remote_address(channel))
        {
            fvm_channel_is_closed(channel, &closed);
        }
        fvm_resource_fault(context,
                           closed ? FVM_RESOURCE_CLOSED
                           : file ? FVM_RESOURCE_IO
                                  : FVM_RESOURCE_FAILURE,
                           fvm_channel_identity(channel),
                           "channel.send",
                           fvm_channel_remote_address(channel));
        fvm_debug_resource_error(
            context, fvm_channel_identity(channel), "channel.send", fvm_channel_remote_address(channel));
    }
    return result;
}


/* [GC:] EN: Read or peek one channel value. A local cell obtains a receiving
 * wrapper before the packet releases its lease. The caller owns the value.
 * RU: Прочитать либо посмотреть значение канала. Локальная ячейка получает
 * обёртку до освобождения аренды пакета. Значение принадлежит получателю. */
static FVM_Result
recv_value(FVM_Context *context, FVM_Channel *channel, FVM_Value *out, int blocking, bool peek, size_t index)
{

    /* Initialization / Инициализация локального состояния. */
    int file = 0;
    void *raw = 0;
    FVM_Value value;
    FVM_Result result;
    if (!context || !channel || !out || context->destroying)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    fvm_channel_is_stream(channel, &file);
    if (file)
    {
        unsigned char *data = 0;
        size_t size = 0;
        try
        { /* Define PathScope struct and its representation. */


            struct PathScope
            {
                FVM_Context *context;
                fvm_detail::string previous;


                /* Initialize Path Scope and its owned state. */
                PathScope(FVM_Context *c, const char *path) : context(c), previous(c->resource_recv_path)
                {
                    if (path)
                    {
                        c->resource_recv_path = path;
                    }
                }


                /* Release the resources owned by this PathScope instance. */
                ~PathScope()
                {
                    context->resource_recv_path.swap(previous);
                }
            } provenance(context, fvm_channel_file_path(channel));

            result = peek ? fvm_channel_stream_peek(context, channel, index, &data, &size)
                          : fvm_channel_stream_recv(context, channel, &data, &size, blocking);
            if (result == FVM_OK)
            {
                result = fvm_value_deserialize(context, data, size, out);
            }
            fvm_serialized_free(data);
            if (result == FVM_ERROR)
            {
                int closed = 0;
                if (!fvm_channel_remote_address(channel))
                {
                    fvm_channel_is_closed(channel, &closed);
                }
                fvm_resource_fault(context,
                                   closed ? FVM_RESOURCE_CLOSED : FVM_RESOURCE_IO,
                                   fvm_channel_identity(channel),
                                   "channel.recv",
                                   fvm_channel_remote_address(channel));
                fvm_debug_resource_error(
                    context, fvm_channel_identity(channel), "channel.recv", fvm_channel_remote_address(channel));
            }
            return result;
        }
        catch (...)
        {
            fvm_serialized_free(data);
            return FVM_OUT_OF_MEMORY;
        }
    }
    result = peek ? fvm_channel_peek_mixed(channel, index, &value, &raw)
                  : fvm_channel_recv_mixed(channel, &value, &raw, blocking);
    if (result != FVM_OK)
    {
        if (result == FVM_ERROR)
        {
            int closed = 0;
            fvm_channel_is_closed(channel, &closed);
            fvm_resource_fault(context,
                               closed ? FVM_RESOURCE_CLOSED : FVM_RESOURCE_FAILURE,
                               fvm_channel_identity(channel),
                               "channel.recv",
                               0);
            fvm_debug_resource_error(context, fvm_channel_identity(channel), "channel.recv", 0);
        }
        return result;
    }
    if (raw)
    {
        Packet *packet = (Packet *)raw;
        if (!peek)
        {
            unregister_packet(packet);
        }
        if (packet->cell)
        {
            result = fvm_local_ref_import(context, packet->cell, out);
        }
        else
        {
            ResourceScope scope(context, packet);
            result = fvm_value_deserialize(context, packet->data, packet->size, out);
        }
        release(packet);
        return result;
    }
    try
    {
        *out = value;
        if (value.type == FVM_VALUE_STRING)
        {
            size_t length = fvm_string_size(value);
            char *copy = new (std::nothrow) char[length + 1];
            if (!copy)
            {
                result = FVM_OUT_OF_MEMORY;
            }
            else
            {
                std::memcpy(copy, value.string, length);
                copy[length] = 0;
                try
                {
                    /* [GC:] Register owned bytes and their counted length together; failed
                     * insertion leaves caller cleanup active. */
                    fvm_context_adopt_string(context, copy, length);
                }
                catch (...)
                {
                    delete[] copy;
                    throw;
                }
                out->string = copy;
            }
        }
    }
    catch (...)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    fvm_channel_message_release(&value);
    if (result != FVM_OK)
    {
        fvm_value_undefined(out);
    }
    return result;
}


/* Receive channel value. */
extern "C" FVM_Result fvm_channel_recv_value(FVM_Context *c, FVM_Channel *ch, FVM_Value *out, int blocking)
{
    return recv_value(c, ch, out, blocking, false, 0);
}


/* [GC:] Decode an independent inspection graph without consuming its queue/file record; the
 * caller must retain a root if the returned graph is kept across a later collection. */
extern "C" FVM_Result fvm_debug_channel_message(FVM_Context *c, FVM_Channel *ch, size_t index, FVM_Value *out)
{
    return recv_value(c, ch, out, 0, true, index);
}


/* Send channel wire. */
FVM_Result fvm_channel_send_wire(FVM_Channel *channel, const unsigned char *data, size_t size)
{
    if (!data || size < 16 || size > 64UL * 1024 * 1024)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Packet *p = new (std::nothrow) Packet;
    if (!p)
    {
        return FVM_OUT_OF_MEMORY;
    }
    p->data = (unsigned char *)std::malloc(size);
    if (!p->data)
    {
        delete p;
        return FVM_OUT_OF_MEMORY;
    }


    /* Computation / Вычисление и обновление состояния. */
    std::memcpy(p->data, data, size);
    p->size = size;
    FVM_Result r = register_packet(p, channel);
    if (r == FVM_OK)
    {
        r = fvm_channel_packet_send(channel, p, release, retain_packet, 0);
    }
    if (r != FVM_OK)
    {
        delete p;
    }
    return r;
}


/* Encode a retained peek or an owned receive packet for transport without VM pointers. */
static FVM_Result
channel_wire(FVM_Context *c, FVM_Channel *ch, unsigned char **out, size_t *size, bool peek, size_t index)
{

    /* Initialization / Инициализация локального состояния. */
    void *raw = 0;
    FVM_Value value;

    /* Computation / Вычисление и обновление состояния. */
    *out = 0;
    *size = 0;
    FVM_Result r =
        peek ? fvm_channel_peek_mixed(ch, index, &value, &raw) : fvm_channel_recv_mixed(ch, &value, &raw, 0);
    if (r != FVM_OK)
    {
        return r;
    }
    if (!raw)
    {
        r = fvm_value_serialize(c, &value, out, size);
        fvm_channel_message_release(&value);
        return r;
    }
    Packet *p = (Packet *)raw;
    /* A peek retains the packet while the queue keeps its registration and ownership. */
    if (!peek)
    {
        unregister_packet(p);
    }
    if (p->cell)
    {
        r = FVM_UNSUPPORTED;
    }
    else if (p->resources.empty())
    {
        *out = (unsigned char *)std::malloc(p->size);
        if (!*out)
        {
            r = FVM_OUT_OF_MEMORY;
        }
        else
        {
            std::memcpy(*out, p->data, p->size);
            *size = p->size;
        }
    }
    else
    {
        {


            ResourceScope scope(c, p);
            r = fvm_value_deserialize(c, p->data, p->size, &value);
        }
        if (r == FVM_OK)
        {


            ResourceScope scope(c, 0);
            r = fvm_value_serialize(c, &value, out, size);
        }
    }
    release(p);
    return r;
}


/* Remove and encode the next queued value for remote receipt. */
FVM_Result fvm_channel_recv_wire(FVM_Context *c, FVM_Channel *ch, unsigned char **out, size_t *size)
{
    return channel_wire(c, ch, out, size, false, 0);
}


/* Copy and encode an indexed queued value while preserving queue order and ownership. */
FVM_Result fvm_channel_peek_wire(FVM_Context *c, FVM_Channel *ch, size_t index, unsigned char **out, size_t *size)
{
    return channel_wire(c, ch, out, size, true, index);
}
