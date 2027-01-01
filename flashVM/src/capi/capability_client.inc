/* Copyright (c) 2027 bhgv
 * EN: Graph adapters and remote channel and mutex requests.
 * RU: Адаптеры графов и обращения к удалённым каналам и мьютексам.
 */


struct AdapterContext
{
    FVM_Context *context;       /* [GC:] Per-request graph conversion context, null before creation. */
    FVM_ResourceBroker *broker; /* [GC:] Borrowed authority used to export shared native capabilities. */


    /* EN: [GC:] Start without publishing an adapter or claiming a broker reference.
     * RU: Создать пустой адаптер без регистрации и ссылки на брокер. */
    AdapterContext() : context(0), broker(0)
    {
    }


    /* EN: [GC:] Create transient graph storage without adding a persistent mutex ownership peer.
     * RU: Создать временную кучу графа без постоянного владельца мьютекса. */
    FVM_Result create(FVM_ResourceBroker *authority)
    { /* [GC:] Failure leaves no context or lifetime-counter mutation. */
        FVM_Result result = fvm_context_create(authority->runtime, &context);
        if (result != FVM_OK)
        {
            return result;
        }
        /* [GC:] The service owns the broker while this request runs; the VM pointer is borrowed. */
        broker = authority;
        context->broker = authority;


        Lock guard(authority->sync);
        /* [GC:] Publish adapter lifetime only after complete context initialization. */
        ++authority->adapter_contexts;
        /* [GC:] Saturating history never wraps on long-running services. */
        if (authority->adapter_requests < ULONG_MAX)
        {
            ++authority->adapter_requests;
        }
        return FVM_OK;
    }


    /* EN: [GC:] Destroy invisible transport replicas without executing their user __gc handlers.
     * RU: Удалить временные копии без вызовов пользовательских финализаторов. */
    ~AdapterContext()
    {
        if (!context)
        {
            return;
        }
        /* [GC:] Graph conversion must not produce extra user finalizer effects in an intermediary
         * VM. */
        for (size_t i = 0; i < context->objects.size(); ++i)
        {
            /* [GC:] Every intermediate shell skips user finalizer dispatch during adapter teardown.
             */
            context->objects[i]->finalized = true;
        }
        /* [GC:] The borrowed broker must not be released by ordinary context teardown. */
        context->broker = 0;
        /* [GC:] Native payload references and all arena buffers are released on every dispatch
         * exit. */
        fvm_context_destroy(context);


        Lock guard(broker->sync);
        /* [GC:] No adapter remains live when the request's serialized reply is published. */
        --broker->adapter_contexts;
    }
};

/* Distinguish process identities even when context counters coincide on two
   machines. The nonce is initialized once under the registry lock. */
char client_nonce[33] = {0};


/* EN: Copy the process nonce to out on success.
 * RU: Скопировать идентификатор процесса в буфер out либо сообщить об ошибке. */
bool nonce(char *out)
{
    fvm_port_registry_lock();
    bool ok = client_nonce[0] || hex(client_nonce);
    if (ok)
    {
        std::memcpy(out, client_nonce, 33);
    }
    fvm_port_registry_unlock();
    return ok;
}

/* Optional error records have a portable fixed layout defined by the fault codec. */
const size_t fault_record_size = FVM_FAULT_WIRE_SIZE;


/* EN: Send size bytes from input with op and return the response via output and length.
 * RU: Передать запрос op и size байтов input от c к r и вернуть ответ и его длину. */
FVM_Result
rpc(Remote *r, FVM_Context *c, int op, const unsigned char *input, size_t size, unsigned char **output, size_t *length)
{
    if (output)
    {
        *output = 0;
    }
    if (length)
    {
        *length = 0;
    }
    if (size > limit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char header[112];


    /* Computation / Вычисление и обновление состояния. */
    std::memset(header, 0, sizeof(header));
    std::memcpy(header, "FVMC", 4);
    header[4] = 1;
    header[5] = (unsigned char)op;
    header[6] = (unsigned char)r->kind;
    std::memcpy(header + 8, r->session.c_str(), 32);
    std::memcpy(header + 40, r->token.c_str(), 32);
    char id[33];
    if (!nonce(id))
    {
        return FVM_ERROR;
    }


    /* Computation / Вычисление и обновление состояния. */
    std::memcpy(header + 72, id, 32);
    put(header + 104, c ? c->identity : 0);
    put(header + 108, (unsigned long)size);
    FVM_PortSocket *socket = fvm_port_tcp_connect(r->host.c_str(), r->port);
    if (!socket)
    {
        fvm_resource_fault(c, FVM_RESOURCE_UNREACHABLE, 0, "network.connect", r->uri.c_str());
        fvm_debug_resource_error(c, 0, "network.connect", r->uri.c_str());
        return FVM_ERROR;
    }
    fvm_port_socket_timeout(socket, 2000);

    /* Initialization / Инициализация локального состояния. */
    unsigned char response[8];
    bool ok = transfer(socket, header, sizeof(header), true) &&
              (!size || transfer(socket, (void *)input, size, true)) && transfer(socket, response, 8, false);
    FVM_Result result = FVM_ERROR;
    if (ok)
    {
        unsigned long status = get(response), n = get(response + 4);
        result = status == 0 ? FVM_OK : status == 5 ? FVM_NOT_FOUND : status == 2 ? FVM_OUT_OF_MEMORY : FVM_ERROR;
        if (status >= FVM_RESOURCE_CLOSED && status <= FVM_RESOURCE_FAILURE)
        {
            fvm_resource_fault(c, status, 0, "network.request", r->uri.c_str());
        }
        if (n > limit || (!output && n))
        {
            ok = false;
        }
        else if (n)
        {
            *output = (unsigned char *)std::malloc(n);
            if (!*output)
            {
                result = FVM_OUT_OF_MEMORY;
                ok = false;
            }
            else if (!transfer(socket, *output, n, false))
            {
                ok = false;
            }
        }
        /* Optional metadata never changes the primary status or accepts partial/unverified fields.
         */
        if (ok && result == FVM_ERROR && status >= FVM_RESOURCE_CLOSED && status <= FVM_RESOURCE_FAILURE)
        {
            if (c && c->fault_pending)
            {
                fvm_fault_wire_decode(&c->fault, output ? *output : 0, (size_t)n);
            }
        }
        if (ok && length)
        {
            *length = (size_t)n;
        }
    }
    fvm_port_socket_close(socket);
    if (!ok)
    {
        if (output)
        {
            std::free(*output);
            *output = 0;
        }
        result = FVM_ERROR;
    }
    if (result == FVM_ERROR)
    {
        fvm_resource_fault(
            c, ok ? FVM_RESOURCE_FAILURE : FVM_RESOURCE_DISCONNECTED, 0, "network.request", r->uri.c_str());
        fvm_debug_resource_error(c, 0, "network.request", r->uri.c_str());
    }
    return result;
}


/* EN: Send op for remote mutex raw and decode its state into out.
 * RU: Послать операцию op над удалённым мьютексом raw и вернуть байт состояния в out. */
FVM_Result mutex_request(void *raw, FVM_Context *c, int op, int *out)
{

    /* Initialization / Инициализация локального состояния. */
    unsigned char *data = 0;
    size_t size = 0;
    FVM_Result r = rpc((Remote *)raw, c, op, 0, 0, &data, &size);
    if (r == FVM_OK)
    {
        if (size != 1)
        {
            r = FVM_ERROR;
        }
        else if (out)
        {
            *out = data[0];
        }
    }
    std::free(data);
    return r;
}


/* EN: Send a channel operation with data and poll only when blocking permits it.
 * RU: Передать запрос канала и буфер data. Флаг blocking разрешает ждать ответа. */
FVM_Result channel_request(void *raw,
                           FVM_Context *c,
                           int op,
                           const unsigned char *data,
                           size_t size,
                           unsigned char **out,
                           size_t *length,
                           int blocking)
{
    FVM_Result r;
    do
    {
        int stop = 0;
        if (c && c->worker)
        {
            fvm_worker_stop_requested(c->worker, &stop);
        }
        if (stop)
        {
            return FVM_ERROR;
        }
        unsigned char *discard = 0;
        size_t discarded = 0;
        r = rpc((Remote *)raw, c, op, data, size, out ? out : &discard, length ? length : &discarded);
        std::free(discard);
        if (r == FVM_NOT_FOUND && blocking)
        {
            fvm_port_thread_sleep_us(1000);
        }
    } while (r == FVM_NOT_FOUND && blocking);
    return r;
}


/* EN: Release the owned remote resource descriptor p.
 * RU: Освободить объект удалённого ресурса p. */
void destroy_remote(void *p)
{
    delete (Remote *)p;
}
