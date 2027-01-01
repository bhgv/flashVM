/* Copyright (c) 2027 bhgv
 * EN: Transfer, ownership and revocation of live functions.
 * RU: Передача, владение и отзыв удалённых функций.
 */


/* EN: Read the live-function transfer policy under the authority lock.
 * RU: Проверить разрешение экспорта функций из c под блокировкой. */
bool fvm_function_transfer_enabled(FVM_Context *c)
{
    if (!c || !c->broker)
    {
        return false;
    }


    Lock guard(c->broker->sync);
    FunctionOwner *owner = function_owner(c->broker, c);
    return !c->broker->stopped && owner && owner->transfer;
}


/* EN: Recognize proxies independently of transfer policy, including forwarded references.
 * RU: Проверить, является ли function удалённой ссылкой. */
bool fvm_function_is_proxy(FVM_Object *function)
{
    return function && function->invocable.callback == function_proxy;
}


/* EN: Create/reconfigure host-owned export policy before transferring heap ownership.
 * RU: Настроить политику экспорта до передачи кучи брокеру. */
extern "C" FVM_Result fvm_context_function_transfer(FVM_Context *c, int enabled)
{
    if (!c || !c->broker || (enabled != 0 && enabled != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        Lock guard(c->broker->sync);
        if (c->broker->stopped)
        {
            return FVM_ERROR;
        }
        FunctionOwner *owner = function_owner(c->broker, c);
        if (owner && (owner->serving || owner->active))
        {
            return FVM_ERROR;
        }
        if (!owner)
        {
            FunctionOwner entry;
            entry.context = c;
            c->broker->function_owners.push_back(entry);
            owner = function_owner(c->broker, c);
        }
        owner->transfer = enabled != 0;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN: Transfer exclusive ownership to the broker or wait until all original-heap calls finish.
 * RU: Передать кучу c брокеру либо дождаться завершения вызовов и вернуть её. */
extern "C" FVM_Result fvm_context_function_serve(FVM_Context *c, int enabled)
{
    if (!c || !c->broker || (enabled != 0 && enabled != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ResourceBroker *b = c->broker;


    Lock guard(b->sync);
    FunctionOwner *owner = function_owner(b, c);
    if (!owner || (b->stopped && enabled) || fvm_port_thread_is_current(b->thread))
    {
        return FVM_ERROR;
    }
    if (enabled)
    { /* An already handed-off heap may currently be executing on the service thread. */
        if (owner->serving)
        {
            return FVM_OK;
        }
        if (c->gc_frames || c->gc_native_depth || c->script_depth || c->destroying || c->gc_collecting ||
            c->exception_pending || c->fault_pending)
        {
            return FVM_INVALID_ARGUMENT;
        }
        owner->serving = true;
    }
    else
    {
        owner->serving = false;
        while ((owner = function_owner(b, c))->active)
        {
            fvm_port_sync_wait(b->sync);
        }
    }
    return FVM_OK;
}


/* EN: [GC:] Retire one canonical original target and release only its authority-owned root.
 * RU: Убрать одну цель и снять её отдельное закрепление в брокере. */
extern "C" FVM_Result fvm_context_function_revoke(FVM_Context *c, FVM_Object *function)
{
    if (!c || !c->broker || !function)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ResourceBroker *broker = c->broker;


    Lock guard(broker->sync);
    FunctionOwner *owner = function_owner(broker, c);
    /* Check the handoff state before reading any object from a potentially active heap. */
    if (owner && (owner->serving || owner->active))
    {
        return FVM_ERROR;
    }
    if (c->destroying || function->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < broker->entries.size(); ++i)
    {
        if (broker->entries[i].kind == FVM_FUNCTION_CAPABILITY_KIND && broker->entries[i].owner == c &&
            broker->entries[i].handle == function)
        {
            FVM_Result status = fvm_gc_unpin(c, function);
            if (status != FVM_OK)
            {
                return status;
            }
            broker->entries.erase(broker->entries.begin() + i);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: [GC:] Reclaim an idle original heap before destruction or broker replacement.
 * RU: Вернуть простаивающую кучу перед её удалением или сменой брокера. */
FVM_Result fvm_function_context_quiesce(FVM_Context *c)
{
    if (!c || !c->broker)
    {
        return FVM_OK;
    }
    FVM_ResourceBroker *b = c->broker;


    Lock guard(b->sync);
    FunctionOwner *owner = function_owner(b, c);
    if (!owner)
    {
        return FVM_OK;
    }
    if (owner->active && fvm_port_thread_is_current(b->thread))
    {
        return FVM_ERROR;
    }
    owner->serving = false;
    while ((owner = function_owner(b, c))->active)
    {
        fvm_port_sync_wait(b->sync);
    }
    return FVM_OK;
}


/* EN: [GC:] Remove all exported roots on the original owner thread before its heap is released.
 * RU: Снять корни брокера до освобождения кучи c. */
void fvm_function_context_cleanup(FVM_Context *c)
{
    if (!c || !c->broker || fvm_function_context_quiesce(c) != FVM_OK)
    {
        return;
    }
    FVM_ResourceBroker *b = c->broker;


    Lock guard(b->sync);
    for (size_t i = b->entries.size(); i; --i)
    {
        if (b->entries[i - 1].kind == FVM_FUNCTION_CAPABILITY_KIND && b->entries[i - 1].owner == c)
        {
            fvm_gc_unpin(c, (FVM_Object *)b->entries[i - 1].handle);
            b->entries.erase(b->entries.begin() + (i - 1));
        }
    }
    for (size_t i = b->function_owners.size(); i; --i)
    {
        if (b->function_owners[i - 1].context == c)
        {
            b->function_owners.erase(b->function_owners.begin() + (i - 1));
        }
    }
}


/* EN: Export a stable random target ID while retaining the exact original managed function.
 * RU: Сохранить корень function и записать стабильный адрес в uri. */
FVM_Result fvm_function_capability_export(FVM_Context *c, FVM_Object *function, fvm_detail::string &uri)
{
    if (!c || !function || function->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fvm_function_is_proxy(function))
    {
        FVM_Object *capture = function->invocable.root;
        if (!capture || capture->owner != c)
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_detail::map<fvm_detail::string, FVM_Value>::iterator address = capture->properties.find("uri");
        if (address == capture->properties.end() || address->second.type != FVM_VALUE_STRING)
        {
            return FVM_INVALID_ARGUMENT;
        }
        uri = address->second.string;
        return FVM_OK;
    }
    if (!function->invocable.callback || !c->broker)
    {
        return FVM_UNSUPPORTED;
    }
    if (fvm_native_lease_function(function) && !fvm_native_lease_active(function))
    {
        return FVM_NOT_FOUND;
    }
    FVM_ResourceBroker *b = c->broker;


    Lock guard(b->sync);
    FunctionOwner *owner = function_owner(b, c);
    if (b->stopped || !owner || !owner->transfer)
    {
        return FVM_UNSUPPORTED;
    }
    fvm_detail::string token;
    for (size_t i = 0; i < b->entries.size(); ++i)
    {
        if (b->entries[i].kind == FVM_FUNCTION_CAPABILITY_KIND && b->entries[i].owner == c &&
            b->entries[i].handle == function)
        {
            token = b->entries[i].token;
        }
    }
    bool publish = token.empty();
    if (publish)
    {
        char id[FVM_FUNCTION_RPC_ID_STORAGE];
        if (!hex(id))
        {
            return FVM_ERROR;
        }
        token = id;
    }

    /* Finish allocating the caller's URI before publishing a new retained target. */
    char address[FVM_FUNCTION_RPC_URI_CAPACITY];
    std::sprintf(address,
                 "fvm://%s:%u/%s/%s/%lu",
                 b->host.c_str(),
                 (unsigned)b->port,
                 b->session.c_str(),
                 token.c_str(),
                 FVM_FUNCTION_CAPABILITY_KIND);
    uri = address;
    if (publish)
    {
        Entry entry;
        entry.kind = FVM_FUNCTION_CAPABILITY_KIND;
        entry.owner = c;
        entry.handle = function;
        std::memcpy(entry.token, token.c_str(), sizeof(entry.token));
        FVM_Result status = fvm_gc_pin(c, function);
        if (status != FVM_OK)
        {
            return status;
        }
        try
        {
            b->entries.push_back(entry);
        }
        catch (...)
        {
            fvm_gc_unpin(c, function);
            throw;
        }
    }
    return FVM_OK;
}


/* EN: [GC:] Build a managed callable facade; no foreign code or userdata pointer is copied.
 * RU: Создать управляемый объект вызова по uri. Указатели между кучами не копируются. */
FVM_Result fvm_function_capability_import(FVM_Context *c, const char *uri, FVM_Object **out)
{
    if (!c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    Remote parsed;
    if (!parse(uri, parsed) || parsed.kind != FVM_FUNCTION_CAPABILITY_KIND)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *capture = 0;
    FVM_Result status = fvm_object_create(c, &capture);
    if (status != FVM_OK)
    {
        return status;
    }


    FVM_ObjectRootScope roots(c, capture);
    FVM_Value address;
    fvm_value_string(&address, uri);
    status = fvm_object_set(c, capture, "uri", &address);
    return status == FVM_OK ? fvm_function_create_native(c, function_proxy, capture, capture, out) : status;
}
