/* Copyright (c) 2027 bhgv
 * EN: Resource dispatch and the broker service loop.
 * RU: Обработка запросов и цикл обслуживания брокера.
 */


/* EN: Read the closed state of entry e into out.
 * RU: Записать в out признак закрытия ресурса e. */
FVM_Result closed(const Entry &e, int *out)
{
    return e.kind == 8 ? fvm_mutex_is_closed((FVM_Mutex *)e.handle, out)
                       : fvm_channel_is_closed((FVM_Channel *)e.handle, out);
}


/* EN: Preserve a structured nested resource cause instead of replacing it with broker failure.
 * RU: Сохранить сведения о вложенной ошибке при обращении к каналу. */
FVM_Result channel_result(FVM_Result result, FVM_Context *context, unsigned long &fault, FVM_ExceptionInfo &details)
{
    if (result != FVM_OK && context && context->fault_pending && context->fault.code >= FVM_RESOURCE_CLOSED &&
        context->fault.code <= FVM_RESOURCE_FAILURE)
    {
        fault = context->fault.code;
        /* Copy before a scoped adapter destroys its heap and pending diagnostic storage. */
        details = context->fault;
    }
    return result;
}


/* EN: Dispatch one validated request on b and return response bytes or a fault.
 * RU: Обработать заголовок и данные на стороне брокера и выдать ответ либо ошибку. */
FVM_Result dispatch(FVM_ResourceBroker *b,
                    const unsigned char *h,
                    const unsigned char *input,
                    size_t size,
                    unsigned char **output,
                    size_t *length,
                    unsigned long &fault,
                    FVM_ExceptionInfo &details)
{
    fault = FVM_RESOURCE_STALE;

    /* Initialization / Инициализация локального состояния. */
    Entry e;
    FVM_Context *c = 0;
    /* [GC:] Wire transformations use a scoped replica heap instead of persistent client state. */
    AdapterContext adapter;
    {


        Lock guard(b->sync);
        if (b->stopped || std::memcmp(h + 8, b->session.c_str(), 32))
        {
            return FVM_ERROR;
        }
        bool found = false;
        for (size_t i = 0; i < b->entries.size(); ++i)
        {
            if (b->entries[i].kind == h[6] && !std::memcmp(h + 40, b->entries[i].token, FVM_CAPABILITY_TOKEN_BYTES))
            {
                e = b->entries[i];
                found = true;
                break;
            }
        }
        if (!found)
        {
            return FVM_ERROR;
        }
        /* [GC:] Only mutex ownership operations need a stable client-context identity. */
        if ((h[5] == 1 || h[5] == 2) && e.kind == 8)
        {
            if (!get(h + FVM_CAPABILITY_PEER_CONTEXT_OFFSET) ||
                !valid_hex_bytes(h + FVM_CAPABILITY_PEER_SOURCE_OFFSET, FVM_CAPABILITY_PEER_SOURCE_BYTES))
            {
                return FVM_INVALID_ARGUMENT;
            }
            char key[FVM_CAPABILITY_PEER_KEY_STORAGE];
            std::memcpy(key, h + FVM_CAPABILITY_PEER_SOURCE_OFFSET, FVM_CAPABILITY_PEER_SOURCE_BYTES);
            std::sprintf(key + FVM_CAPABILITY_PEER_SOURCE_BYTES,
                         FVM_CAPABILITY_PEER_CONTEXT_FORMAT,
                         static_cast<unsigned long>(static_cast<uint32_t>(get(h + FVM_CAPABILITY_PEER_CONTEXT_OFFSET))));
            for (size_t i = 0; i < b->peers.size(); ++i)
            {
                if (!std::strcmp(b->peers[i].key, key))
                {
                    c = b->peers[i].context;
                }
            }
            if (!c)
            {
                Peer peer;
                std::memcpy(peer.key, key, sizeof(peer.key));
                FVM_Result r = fvm_context_create(b->runtime, &peer.context);
                if (r != FVM_OK)
                {
                    return r;
                }
                peer.context->broker = b; // Borrowed; service owns all peer contexts.
                try
                {
                    b->peers.push_back(peer);
                }
                catch (...)
                {
                    peer.context->broker = 0;
                    fvm_context_destroy(peer.context);
                    throw;
                }
                c = peer.context;
            }
        }
    }
    fault = FVM_RESOURCE_FAILURE;
    /* [GC:] Receipt/inspection allocate graph state only for this authorized channel request. */
    if ((h[5] == 6 || h[5] == 9) && e.kind == 1)
    { /* [GC:] Adapter creation failure occurs before a queue packet can be consumed. */
        FVM_Result result = adapter.create(b);
        if (result != FVM_OK)
        {
            return result;
        }
        /* [GC:] The codec/export helper sees the borrowed authority for this scoped heap. */
        c = adapter.context;
    }
    if (c)
    {
        fvm_exception_clear(c);
    }

    /* Initialization / Инициализация локального состояния. */
    int state = 0;
    FVM_Result r = closed(e, &state);
    if (r != FVM_OK)
    {
        return r;
    }
    if (h[5] != 0 && h[5] != 8 && state)
    {
        fault = FVM_RESOURCE_CLOSED;
        return FVM_ERROR;
    }
    if (h[5] == 0 || (h[5] == 3 && e.kind == 8) || h[5] == 4 || (h[5] == 1 && e.kind == 8) ||
        (h[5] == 2 && e.kind == 8))
    {
        if (size)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (h[5] == 1)
        {
            r = fvm_mutex_set(c, (FVM_Mutex *)e.handle, 0);
        }
        else if (h[5] == 2)
        {
            r = fvm_mutex_reset(c, (FVM_Mutex *)e.handle);
        }
        else if (h[5] == 3)
        {
            r = fvm_mutex_touch((FVM_Mutex *)e.handle, &state);
        }
        else if (h[5] == 4)
        {
            if (e.kind == 8)
            {
                r = fvm_mutex_close((FVM_Mutex *)e.handle);
            }
            else
            {
                fvm_channel_close((FVM_Channel *)e.handle);
            }
            state = 1;
        }
        if (r != FVM_OK)
        {
            if (c && c->fault_pending)
            {
                fault = c->fault.code;
                details = c->fault;
            }
            return r;
        }
        *output = (unsigned char *)std::malloc(1);
        if (!*output)
        {
            return FVM_OUT_OF_MEMORY;
        }
        **output = (unsigned char)state;
        *length = 1;
        return FVM_OK;
    }
    if (e.kind != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* Debug controls are nonblocking on the authority, including a frozen receive queue. */
    if (h[5] == 7)
    {
        if (size != 1 || input[0] > 1)
        {
            return FVM_INVALID_ARGUMENT;
        }
        return fvm_debug_channel_freeze((FVM_Channel *)e.handle, input[0]);
    }
    if (h[5] == 8)
    {
        if (size)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_DebugChannel snapshot;
        r = fvm_debug_channel_state((FVM_Channel *)e.handle, &snapshot);
        if (r != FVM_OK)
        {
            return r;
        }
        if (snapshot.pending > 4294967295UL || snapshot.capacity > 4294967295UL)
        {
            return FVM_UNSUPPORTED;
        }
        *output = (unsigned char *)std::malloc(12);
        if (!*output)
        {
            return FVM_OUT_OF_MEMORY;
        }
        put(*output, (unsigned long)snapshot.pending);
        put(*output + 4, (unsigned long)snapshot.capacity);
        put(*output + 8, (snapshot.closed ? 1UL : 0UL) | (snapshot.frozen ? 2UL : 0UL));
        *length = 12;
        return FVM_OK;
    }
    int stream = 0;
    fvm_channel_is_stream((FVM_Channel *)e.handle, &stream);
    /* Inspection bypasses read freezing, retains queue packets and restores file cursors. */
    if (h[5] == 9)
    {
        if (size != 4)
        {
            return FVM_INVALID_ARGUMENT;
        }
        size_t index = (size_t)get(input);
        r = stream ? fvm_channel_file_peek_record((FVM_Channel *)e.handle, index, output, length)
                   : fvm_channel_peek_wire(c, (FVM_Channel *)e.handle, index, output, length);
        return channel_result(r, c, fault, details);
    }
    if (h[5] == 5)
    {
        /* The VM graph decoder validates contents at receipt. Reject truncated
           records before enqueueing so a malformed peer cannot split framing. */
        if (size < 16 ||
            (std::memcmp(input, "FVMG\0\0\0", 7) || (input[FVM_GRAPH_VERSION_OFFSET] < FVM_GRAPH_MIN_WIRE_VERSION ||
                                                     input[FVM_GRAPH_VERSION_OFFSET] > FVM_GRAPH_WIRE_VERSION)) ||
            get(input + 8) != size - 16 || get(input + 12) != (unsigned long)crc32(0, input + 16, (uInt)(size - 16)))
        {
            return FVM_ERROR;
        }
        return stream ? fvm_channel_stream_send(c, (FVM_Channel *)e.handle, input, size)
                      : fvm_channel_send_wire((FVM_Channel *)e.handle, input, size);
    }
    if (h[5] == 6 && !size)
    {
        r = stream ? fvm_channel_stream_recv(c, (FVM_Channel *)e.handle, output, length, 0)
                   : fvm_channel_recv_wire(c, (FVM_Channel *)e.handle, output, length);
        return channel_result(r, c, fault, details);
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN: Serve connections until the broker in arg stops.
 * RU: Обслуживать соединения брокера arg до его остановки. */
void serve(void *arg)
{
    FVM_ResourceBroker *b = (FVM_ResourceBroker *)arg;
    for (;;)
    {
        {


            Lock guard(b->sync);
            if (b->stopped)
            {
                break;
            }
        }
        FVM_PortSocket *s = fvm_port_tcp_accept(b->listener, 100);
        if (!s)
        {
            continue;
        }
        fvm_port_socket_timeout(s, 2000);
        unsigned char h[112], response[8], *input = 0, *output = 0;
        size_t length = 0;
        FVM_Result result = FVM_ERROR;
        unsigned long fault = FVM_RESOURCE_FAILURE;
        FVM_ExceptionInfo details;
        std::memset(&details, 0, sizeof(details));
        bool received = transfer(s, h, sizeof(h), false);
        if (received && !std::memcmp(h, "FVMC", 4) && h[4] == FVM_FUNCTION_RPC_VERSION &&
            h[6] == FVM_FUNCTION_CAPABILITY_KIND)
        {
            serve_function(b, s, h);
            fvm_port_socket_close(s);
            continue;
        }
        if (received && !std::memcmp(h, "FVMC", 4) && h[4] == 1 && get(h + 108) <= limit)
        {
            size_t size = (size_t)get(h + 108);
            input = size ? (unsigned char *)std::malloc(size) : 0;
            if ((!size || input) && (!size || transfer(s, input, size, false)))
            {
                try
                {
                    result = dispatch(b, h, input, size, &output, &length, fault, details);
                }
                catch (...)
                {
                    result = FVM_OUT_OF_MEMORY;
                }
            }
        }
        /* Optional details are best-effort; allocation failure preserves the original error code.
         */
        if (result != FVM_OK && result != FVM_NOT_FOUND && result != FVM_OUT_OF_MEMORY)
        {
            std::free(output);
            output = 0;
            length = 0;
            if (details.code == fault && details.kind[0] && details.resource <= 4294967295UL &&
                details.origin_thread <= 4294967295UL)
            {
                output = (unsigned char *)std::malloc(fault_record_size);
                if (output)
                {
                    fvm_fault_wire_encode(output, details);
                    length = fault_record_size;
                }
            }
        }
        put(response, result == FVM_OK ? 0 : result == FVM_NOT_FOUND ? 5 : result == FVM_OUT_OF_MEMORY ? 2 : fault);
        put(response + 4, (unsigned long)length);
        if (transfer(s, response, 8, true) && length)
        {
            transfer(s, output, length, true);
        }
        std::free(input);
        std::free(output);
        fvm_port_socket_close(s);
    }
}
