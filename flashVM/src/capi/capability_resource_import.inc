/* Copyright (c) 2027 bhgv
 * EN: Resolve remote resources to local wrappers.
 * RU: Создание местных обёрток для удалённых ресурсов.
 */


/* EN: Import uri in c as a local wrapper of the expected kind into out.
 * RU: Получить в c локальную ссылку out по адресу uri и ожидаемому типу kind. */
FVM_Result fvm_capability_import(FVM_Context *c, const char *uri, unsigned long kind, FVM_Object **out)
{
    if (!c || c->destroying || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    Remote parsed;
    if (!parse(uri, parsed) || (kind && kind != parsed.kind))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (parsed.kind == FVM_FUNCTION_CAPABILITY_KIND)
    {
        return fvm_function_capability_import(c, uri, out);
    }
    if (c->broker && c->broker->session == parsed.session)
    {


        Lock guard(c->broker->sync);
        if (c->broker->stopped)
        {
            fvm_resource_fault(c, FVM_RESOURCE_STALE, 0, "capability.import", uri);
            fvm_resource_fault_resource(c, parsed.kind, 0, 0);
            fvm_debug_resource_error(c, 0, "capability.import", uri);
            return FVM_ERROR;
        }
        for (size_t i = 0; i < c->broker->entries.size(); ++i)
        {
            const Entry &e = c->broker->entries[i];
            if (e.kind == parsed.kind && !std::strcmp(e.token, parsed.token.c_str()))
            {
                int state = 0;
                FVM_Result r = closed(e, &state);
                if (r != FVM_OK || state)
                {
                    fvm_resource_fault(c, FVM_RESOURCE_CLOSED, 0, "capability.import", uri);
                    fvm_resource_fault_resource(c, e.kind, e.handle, 0);
                    fvm_debug_resource_error(c, 0, "capability.import", uri);
                    return FVM_ERROR;
                }
                return e.kind == 8 ? fvm_extensions_wrap_mutex(c, (FVM_Mutex *)e.handle, out)
                                   : fvm_extensions_wrap_channel(c, (FVM_Channel *)e.handle, out);
            }
        }
        fvm_resource_fault(c, FVM_RESOURCE_STALE, 0, "capability.import", uri);
        fvm_resource_fault_resource(c, parsed.kind, 0, 0);
        return FVM_ERROR;
    }

    /* Initialization / Инициализация локального состояния. */
    unsigned char *data = 0;
    size_t length = 0;
    FVM_Result r = rpc(&parsed, c, 0, 0, 0, &data, &length);
    if (r == FVM_OK && (length != 1 || data[0]))
    {
        fvm_resource_fault(c, length == 1 ? FVM_RESOURCE_CLOSED : FVM_RESOURCE_FAILURE, 0, "capability.import", uri);
        r = FVM_ERROR;
    }
    std::free(data);
    if (r != FVM_OK)
    {
        fvm_resource_fault_resource(c, parsed.kind, 0, 0);
        return r;
    }
    /* Repeated imports in an interpreter preserve proxy wrapper identity. */
    for (size_t i = 0; i < c->objects.size(); ++i)
    {
        FVM_Object *o = c->objects[i];
        if ((unsigned long)o->resource_kind != parsed.kind || !o->resource)
        {
            continue;
        }
        const char *address = parsed.kind == 8 ? fvm_mutex_remote_address((FVM_Mutex *)o->resource)
                                               : fvm_channel_remote_address((FVM_Channel *)o->resource);
        if (address && !std::strcmp(address, uri))
        {
            *out = o;
            return FVM_OK;
        }
    }
    Remote *remote = new (std::nothrow) Remote;
    if (!remote)
    {
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        *remote = parsed;
    }
    catch (...)
    {
        delete remote;
        throw;
    }
    if (parsed.kind == 8)
    {
        FVM_Mutex *m = 0;
        r = fvm_mutex_create_remote(c, remote, mutex_request, destroy_remote, remote->uri.c_str(), &m);
        if (r != FVM_OK)
        {
            delete remote;
            return r;
        }
        r = fvm_extensions_wrap_mutex(c, m, out);
        fvm_mutex_release(m);
    }
    else
    {
        FVM_Channel *ch = 0;
        r = fvm_channel_create_remote(remote, channel_request, destroy_remote, remote->uri.c_str(), &ch);
        if (r != FVM_OK)
        {
            delete remote;
            return r;
        }
        r = fvm_extensions_wrap_channel(c, ch, out);
        fvm_channel_release(ch);
    }
    return r;
}
