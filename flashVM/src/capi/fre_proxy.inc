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


/* [GC:] EN/RU: See avm2/fre_status.hpp. The Function owns the only
 * route to the host record. Do not query a global list or store a raw
 * context pointer in the AVM2 object.
 * RU: См. avm2/fre_status.hpp. Доступ к данным хоста идёт только через
 * регистрацию Function. Объект AVM2 не хранит указатель на контекст. */
FVM_Result fvm_fre_proxy_script(FVM_Context *owner, FVM_Object *proxy,
    const FVM_Value *input, FVM_Value *output)
{
    if (!owner || !proxy || proxy->owner != owner || (input != 0) == (output != 0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value *entry = proxy->indexed.get(FvmFreCallSlot);
    if (!entry || entry->type != FVM_VALUE_OBJECT || !fvm_native_lease_function(entry->object))
    {
        return FVM_NOT_FOUND;
    }
    FREBinding *binding = static_cast<FREBinding *>(fvm_native_lease_data(entry->object, invoke));
    if (!binding || !available(owner) || fvm_fre::current)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FREContext *context = binding->context;
    if (binding != &context->dispatcher || context->proxy != proxy ||
        context->extension->owner != owner || context->extension->busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Operation operation(context->extension, context);
    try
    {
        if (output)
        {
            FVM_Value retained = context->script;
            const FVM_Result status = fvm_native_result(owner, FVM_OK, &retained);
            if (status == FVM_OK)
            {
                *output = retained;
            }
            return status;
        }
        if (fvm_validate_value(owner, input) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* EN: Share the callback type filter, memory budget and replacement
         * protocol. The incoming AS3 operand stays rooted across this call.
         * RU: Использовать проверки типов, бюджет и замену значения из FRE.
         * Входной операнд AS3 остаётся корнем на всё время операции. */
        fvm_fre::Frame frame(fvm_fre::budget_for(owner), owner);
        FREObject value = 0;
        FREResult result = frame.store(*input, &value);
        if (result == FRE_OK)
        {
            fvm_fre::Activation activation(frame);
            result = FRESetContextActionScriptData(context->token, value);
        }
        if (result == FRE_OK)
        {
            return FVM_OK;
        }
        if (result == FRE_INSUFFICIENT_MEMORY)
        {
            return FVM_OUT_OF_MEMORY;
        }
        return result == FRE_ILLEGAL_STATE ? FVM_ERROR : FVM_UNSUPPORTED;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
