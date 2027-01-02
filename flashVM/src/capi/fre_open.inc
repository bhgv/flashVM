/* Copyright (c) 2026 bhgv
 * Copyright (c) 2027 bhgv
 * EN: Share owner attachment and activation for eager and delayed extensions.
 * RU: Общее подключение и запуск обычных и отложенных расширений.
 */


/* EN: Consume the callback before entering trusted code under Operation.
 * On failure finalize once and leave an inert handle for explicit close.
 * RU: Снять callback до входа в доверенный код под защитой Operation.
 * При ошибке завершить один раз и оставить дескриптор для закрытия. */
static FVM_Result activate_extension(FVM_FREExtension *extension)
{
    FREInitializer initializer = extension->pending;
    extension->pending = 0;
    FVM_Result status = FVM_OK;
    try
    {
        initializer(&extension->data, &extension->init, &extension->finish);
        if (!extension->init)
        {
            status = FVM_UNSUPPORTED;
        }
    }
    catch (...)
    {
        status = FVM_ERROR;
    }
    if (status != FVM_OK)
    {
        extension->init = 0;
        extension->finish = 0;
        try
        {
            if (extension->close)
            {
                extension->close(extension->data);
            }
        }
        catch (...)
        {
            status = FVM_ERROR;
        }
        extension->data = 0;
        extension->close = 0;
    }
    return status;
}


/* [GC:] EN: Pin an owner sentinel before invoking a trusted initializer.
 * RU: Закрепить маркер владельца перед вызовом инициализатора. См. fre.h. */
static FVM_Result prepare_extension(FVM_Context *owner, FREInitializer initializer,
    FREFinalizer finalizer, bool delayed, FVM_FREExtension **out)
{
    if (!available(owner) || !initializer || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FREExtension *extension;
    try
    {
        extension = new FVM_FREExtension();
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    extension->owner = owner;
    extension->status_pending = 0;
    extension->status_wake = 0;
    extension->status_state = 0;
    extension->delayed = delayed;
    extension->close = finalizer;
    extension->pending = initializer;
    FVM_Result status;
    {
        Operation operation(extension, 0);
        FVM_Object *object = 0;
        status = fvm_object_create(owner, &object);
        if (status == FVM_OK)
        {
            status = fvm_gc_pin(owner, object);
            if (status == FVM_OK)
            {
                status = fvm_userdata_attach(owner, object, extension, detach);
                if (status != FVM_OK)
                {
                    fvm_gc_unpin(owner, object);
                }
            }
        }
        if (status == FVM_OK)
        {
            extension->sentinel = object;
            if (!delayed)
            {
                status = activate_extension(extension);
                if (status != FVM_OK)
                {
                    release_sentinel(extension);
                }
            }
        }
    }
    if (status != FVM_OK)
    {
        delete extension;
        return status;
    }
    *out = extension;
    return FVM_OK;
}


/* [GC:] EN/RU: Contract in fre.h / Условия в fre.h. */
extern "C" FVM_Result fvm_fre_extension_open(FVM_Context *owner, FREInitializer initializer,
    FREFinalizer finalizer, FVM_FREExtension **out)
{
    return prepare_extension(owner, initializer, finalizer, false, out);
}


/* [GC:] EN: Reserve identity without calling either callback. Only write
 * out after publishing the quota on the same live owner.
 * RU: Занять identity без вызова обработчиков. Записать out только
 * после публикации лимита у того же живого владельца. */
extern "C" FVM_Result fvm_fre_extension_defer(FVM_Context *owner, const char *identity,
    size_t guest_limit, FREInitializer initializer, FREFinalizer finalizer, FVM_FREExtension **out)
{
    if (!out || !identity || !guest_limit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FREExtension *extension = 0;
    FVM_Result status = prepare_extension(owner, initializer, finalizer, true, &extension);
    if (status == FVM_OK)
    {
        status = fvm_fre_extension_publish(extension, identity, guest_limit);
        if (status != FVM_OK)
        {
            fvm_fre_extension_close(extension);
            return status;
        }
        *out = extension;
    }
    return status;
}
