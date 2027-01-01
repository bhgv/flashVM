/* Copyright (c) 2027 bhgv
 * EN: Broker lifecycle, counters and resource publication.
 * RU: Срок жизни брокера, счётчики и публикация ресурсов.
 */


/* EN: Create an authority while containing constructor failures inside the public C ABI.
 * RU: Запустить брокер на bind и port с опубликованным именем host. Вернуть его в out. */
extern "C" FVM_Result
fvm_broker_start(const char *bind, const char *host, unsigned short port, FVM_ResourceBroker **out)
{
    if (!bind || !host || !out || !host[0] || std::strlen(host) > FVM_CAPABILITY_ADVERTISED_HOST_MAX ||
        std::strchr(host, ':') || std::strchr(host, '/'))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    FVM_ResourceBroker *broker = 0;
    FVM_Result failure = FVM_ERROR;
    try
    { /* nothrow covers storage only: member string constructors can still throw. */
        broker = new (std::nothrow) FVM_ResourceBroker;
        if (!broker)
        {
            return FVM_OUT_OF_MEMORY;
        }

        /* Initialize every cleanup-visible handle before the first fallible operation. */
        broker->sync = 0;
        broker->listener = 0;
        broker->thread = 0;
        broker->runtime = 0;
        broker->references = 1;
        broker->stopped = false;
        broker->function_depth = 0;
        /* [GC:] Begin without borrowed graph adapters or persistent peer contexts. */
        broker->adapter_contexts = 0;
        broker->adapter_requests = 0;

        char id[FVM_CAPABILITY_SESSION_STORAGE];
        if (!hex(id))
        {
            throw FVM_ERROR;
        }
        broker->host = host;
        broker->session = id;
        broker->sync = fvm_port_sync_create();
        if (!broker->sync)
        {
            throw FVM_OUT_OF_MEMORY;
        }
        FVM_Config config;
        fvm_config_init(&config);
        config.features = 0;
        FVM_Result status = fvm_runtime_create(&config, &broker->runtime);
        if (status != FVM_OK)
        {
            throw status;
        }
        broker->listener = fvm_port_tcp_listen(bind, port, &broker->port);
        if (!broker->listener)
        {
            throw FVM_ERROR;
        }
        broker->thread = fvm_port_thread_start(serve, broker);
        if (!broker->thread)
        {
            throw FVM_ERROR;
        }
        *out = broker;
        return FVM_OK;
    }
    catch (FVM_Result status)
    {
        failure = status;
    }
    catch (const std::bad_alloc &)
    {
        failure = FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        failure = FVM_ERROR;
    }

    /* [GC:] No service thread exists on failure; release only completely initialized handles. */
    if (broker)
    {
        if (broker->listener)
        {
            fvm_port_socket_close(broker->listener);
        }
        if (broker->runtime)
        {
            fvm_runtime_destroy(broker->runtime);
        }
        if (broker->sync)
        {
            fvm_port_sync_destroy(broker->sync);
        }
        delete broker;
    }
    return failure;
}


/* EN: Return the port of broker b or zero.
 * RU: Вернуть порт брокера b или ноль. */
extern "C" unsigned short fvm_broker_port(FVM_ResourceBroker *b)
{
    return b ? b->port : 0;
}


/* EN: [GC:] Copy synchronized broker lifetime counters without observing mutable VM heaps.
 * RU: Записать счётчики брокера в out под блокировкой без обращения к чужой куче. */
extern "C" FVM_Result fvm_broker_stats(FVM_ResourceBroker *b, FVM_BrokerStats *out)
{
    if (!b || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }


    Lock guard(b->sync);
    /* Stop clears registries outside this lock only after setting stopped under it. */
    if (b->stopped)
    {
        return FVM_ERROR;
    }
    FVM_BrokerStats snapshot;
    snapshot.peer_contexts = b->peers.size();
    snapshot.exported_resources = b->entries.size();
    /* [GC:] Read only scalar counters maintained under the same broker lock. */
    snapshot.adapter_contexts = b->adapter_contexts;
    /* [GC:] The historical creation counter may saturate but never wraps. */
    snapshot.adapter_requests = b->adapter_requests;
    *out = snapshot;
    return FVM_OK;
}


/* EN: Retain broker.
 * RU: Удержать брокер b до следующего парного освобождения. */
extern "C" FVM_Result fvm_broker_retain(FVM_ResourceBroker *b)
{
    if (!b)
    {
        return FVM_INVALID_ARGUMENT;
    }


    Lock guard(b->sync);
    if (b->references == ULONG_MAX)
    {
        return FVM_ERROR;
    }
    ++b->references;
    return FVM_OK;
}


/* EN: Stop broker b and release its transport resources.
 * RU: Остановить поток брокера b и закрыть ресурсы транспорта. */
extern "C" void fvm_broker_stop(FVM_ResourceBroker *b)
{
    if (!b || fvm_port_thread_is_current(b->thread))
    {
        return;
    }
    {


        Lock guard(b->sync);
        if (b->stopped)
        {
            return;
        }
        b->stopped = true;
    }


    /* Computation / Вычисление и обновление состояния. */
    fvm_port_thread_join(b->thread);
    b->thread = 0;
    fvm_port_socket_close(b->listener);
    b->listener = 0;
    for (size_t i = 0; i < b->peers.size(); ++i)
    {
        b->peers[i].context->broker = 0;
        fvm_context_destroy(b->peers[i].context);
    }
    b->peers.clear();


    Lock entries_guard(b->sync);
    for (size_t i = 0; i < b->entries.size(); ++i)
    {
        Entry &e = b->entries[i];
        if (e.kind == 8)
        {
            fvm_mutex_release((FVM_Mutex *)e.handle);
        }
        else if (e.kind != FVM_FUNCTION_CAPABILITY_KIND)
        {
            fvm_channel_release((FVM_Channel *)e.handle);
        }
    }
    /* Function entries retain only owner-managed roots; detach them on the owner thread. */
    for (size_t i = b->entries.size(); i; --i)
    {
        if (b->entries[i - 1].kind != FVM_FUNCTION_CAPABILITY_KIND)
        {
            b->entries.erase(b->entries.begin() + (i - 1));
        }
    }
}


/* EN: Drop one reference to b and free it on last release.
 * RU: Снять ссылку на b и освободить его при последнем обращении. */
extern "C" void fvm_broker_release(FVM_ResourceBroker *b)
{
    if (!b)
    {
        return;
    }
    bool last;
    {


        Lock guard(b->sync);
        last = --b->references == 0;
    }
    if (!last)
    {
        return;
    }
    fvm_broker_stop(b);

    /* Cleanup / Освобождение ресурсов. */
    fvm_runtime_destroy(b->runtime);
    fvm_port_sync_destroy(b->sync);
    delete b;
}


/* EN: Export resource o from c and return its address in uri.
 * RU: Экспортировать ресурс o из c и вернуть его адрес в uri. */
FVM_Result fvm_capability_export(FVM_Context *c, FVM_Object *o, fvm_detail::string &uri)
{
    if (o && (fvm_function_is_proxy(o) ||
              (fvm_function_transfer_enabled(c) &&
               (o->resource_kind == FVM_RESOURCE_NATIVE_FUNCTION || o->resource_kind == FVM_RESOURCE_SCRIPT_FUNCTION))))
    {
        return fvm_function_capability_export(c, o, uri);
    }
    if (!c || c->destroying || !o || o->owner != c || !o->resource ||
        (o->resource_kind != FVM_RESOURCE_CHANNEL && o->resource_kind != FVM_RESOURCE_MUTEX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    Entry entry;

    /* Computation / Вычисление и обновление состояния. */
    entry.kind = (unsigned long)o->resource_kind;
    entry.handle = o->resource;

    /* Initialization / Инициализация локального состояния. */
    int state = 0;
    FVM_Result r = closed(entry, &state);
    if (r != FVM_OK || state)
    {
        fvm_resource_fault(c, state ? FVM_RESOURCE_CLOSED : FVM_RESOURCE_DISCONNECTED, 0, "capability.export", "");
        fvm_resource_fault_resource(c, entry.kind, entry.handle, o->resource_origin);
        fvm_debug_resource_error(c, 0, "capability.export", "");
        return FVM_ERROR;
    }
    const char *address = entry.kind == 8 ? fvm_mutex_remote_address((FVM_Mutex *)entry.handle)
                                          : fvm_channel_remote_address((FVM_Channel *)entry.handle);
    if (address)
    {
        uri = address;
        return FVM_OK;
    }
    FVM_ResourceBroker *b = c->broker;
    if (!b)
    {
        return FVM_UNSUPPORTED;
    }


    Lock guard(b->sync);
    if (b->stopped)
    {
        return FVM_ERROR;
    }
    for (size_t i = 0; i < b->entries.size(); ++i)
    {
        if (b->entries[i].kind == entry.kind && b->entries[i].handle == entry.handle)
        {
            std::memcpy(entry.token, b->entries[i].token, sizeof(entry.token));
        }
    }
    if (!entry.token[0])
    {
        char token[33];
        if (!hex(token))
        {
            return FVM_ERROR;
        }
        std::memcpy(entry.token, token, sizeof(entry.token));
        r = entry.kind == 8 ? fvm_mutex_retain((FVM_Mutex *)entry.handle)
                            : fvm_channel_retain((FVM_Channel *)entry.handle);
        if (r != FVM_OK)
        {
            return r;
        }
        try
        {
            b->entries.push_back(entry);
        }
        catch (...)
        {
            if (entry.kind == 8)
            {
                fvm_mutex_release((FVM_Mutex *)entry.handle);
            }
            else
            {
                fvm_channel_release((FVM_Channel *)entry.handle);
            }
            throw;
        }
    }
    char uri_buffer[512];

    /* Computation / Вычисление и обновление состояния. */
    std::sprintf(uri_buffer,
                 "fvm://%s:%u/%s/%s/%lu",
                 b->host.c_str(),
                 (unsigned int)b->port,
                 b->session.c_str(),
                 entry.token,
                 entry.kind);
    uri = uri_buffer;
    return FVM_OK;
}
