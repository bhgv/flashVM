/* Copyright (c) 2027 bhgv
 * [GC:] EN: Pair one protected FRE call lease with an AS3 event target.
 * RU: Соединить одну регистрацию вызова FRE с получателем событий AS3.
 */


/* [GC:] EN: Publish a single pinned EventDispatcher per context. The
 * object holds a revocable Function and no pointer to the host record.
 * RU: Выдать по одному закреплённому EventDispatcher на контекст.
 * Объект хранит отзываемую Function без указателя на запись хоста. */
extern "C" FVM_Result fvm_fre_context_object(FVM_FREContext *context, FVM_Object **out)
{
    if (!context || !out || context->extension->busy || !available(context->extension->owner))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Context *owner = context->extension->owner;
    Operation operation(context->extension,0);
    try
    {
        if (!context->proxy)
        {
            FVM_Object *function = 0;
            FVM_Object *proxy = 0;
            FVM_Result status = issue_function(context,context->dispatcher,&function);
            if (status == FVM_OK)
            {
                status = fvm_object_create(owner,&proxy);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            FVM_ObjectRootScope root(owner,proxy);
            proxy->resource_kind = FVM_RESOURCE_AVM2_EVENT_DISPATCHER;
            FVM_Value entry;
            fvm_value_undefined(&entry);
            entry.type = FVM_VALUE_OBJECT;
            entry.object = function;
            proxy->indexed[FvmFreCallSlot] = entry;
            status = fvm_gc_pin(owner,proxy);
            if (status != FVM_OK)
            {
                return status;
            }
            context->proxy = proxy;
        }
        *out = context->proxy;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
