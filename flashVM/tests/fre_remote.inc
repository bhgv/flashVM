/* Copyright (c) 2027 bhgv
 * [GC:] EN: Execute an FRE callback on its original heap after broker handoff.
 * RU: Вызвать FRE в исходной куче после передачи управления брокеру.
 */
#ifdef OS_PORTS
unsigned int remote_calls = 0; /* Calls completed on the source / Вызовы на источнике. */


/* EN: Only primitive results cross heaps. Also return a queued status to
 * the local host after it reclaims its heap.
 * RU: Между кучами передаётся только число. Дополнительно послать событие
 * локальному хосту, который получит его после возврата кучи. */
FREObject remote_add(FREContext context, void *data, uint32_t argc, FREObject argv[])
{
    int32_t n = 0;
    FREObject result = 0;
    if (data != &remote_calls || argc != 1 || FREGetObjectAsInt32(argv[0],&n) != FRE_OK || n != 40 ||
        FRENewObjectFromInt32(n+2,&result) != FRE_OK ||
        FREDispatchStatusEventAsync(context,reinterpret_cast<const uint8_t *>("complete"),
            reinterpret_cast<const uint8_t *>("broker")) != FRE_OK)
    {
        return 0;
    }
    ++remote_calls;
    return result;
}


/* EN: Provide one trusted callback to each context on the original heap.
 * RU: Передать каждому контексту исходной кучи один обработчик хоста. */
void remote_table(void *, const uint8_t *, FREContext, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entry = {reinterpret_cast<const uint8_t *>("add"),&remote_calls,remote_add};
    *table = &entry;
    *count = 1;
}


/* EN: Initialize the host registration without extension-level data.
 * RU: Зарегистрировать обработчики без общих данных расширения. */
void remote_open(void **data, FREContextInitializer *init, FREContextFinalizer *close)
{
    *data = 0;
    *init = remote_table;
    *close = 0;
}


/* [GC:] EN: Send both dispatcher and individual Function via the channel
 * protocol. No FRE token is a wire value. Check that deleting the first
 * context retires both of its targets while a second instance still works.
 * RU: Передать по каналу диспетчер и отдельную функцию без токенов FRE.
 * Проверить отзыв обеих целей первого контекста при сохранении второго. */
bool remote_contexts(FVM_Runtime *runtime)
{
    FVM_ResourceBroker *broker = 0;
    FVM_Context *source = 0, *client = 0;
    FVM_Channel *channel = 0;
    FVM_FREExtension *extension = 0;
    FVM_FREContext *first = 0, *other = 0;
    FVM_Object *functions[3], *proxies[3];
    CHECK(fvm_broker_start("127.0.0.1","127.0.0.1",0,&broker) == FVM_OK);
    CHECK(fvm_context_create(runtime,&source) == FVM_OK && fvm_context_create(runtime,&client) == FVM_OK);
    CHECK(fvm_context_set_broker(source,broker) == FVM_OK);
    CHECK(fvm_context_function_transfer(source,1) == FVM_OK && fvm_channel_create(&channel) == FVM_OK);
    CHECK(fvm_fre_extension_open(source,remote_open,0,&extension) == FVM_OK);
    CHECK(fvm_fre_context_create(extension,0,&first) == FVM_OK);
    CHECK(fvm_fre_context_create(extension,"other",&other) == FVM_OK);
    CHECK(fvm_fre_context_dispatcher(first,functions) == FVM_OK);
    CHECK(fvm_fre_context_function(first,"add",3,functions+1) == FVM_OK);
    CHECK(fvm_fre_context_dispatcher(other,functions+2) == FVM_OK);
    FVM_Value result;
    for (unsigned i = 0; i < 3; ++i)
    {
        const FVM_Value fn = object(functions[i]);
        CHECK(fvm_channel_send_value(source,channel,&fn,0) == FVM_OK);
        CHECK(fvm_channel_recv_value(client,channel,&result,0) == FVM_OK && result.type == FVM_VALUE_OBJECT);
        proxies[i] = result.object;
        CHECK(fvm_gc_pin(client,proxies[i]) == FVM_OK);
    }
    FVM_BrokerStats stats;
    CHECK(fvm_broker_stats(broker,&stats) == FVM_OK && stats.exported_resources == 3);
    FVM_Value args[] = {number(0),number(40)};
    CHECK(fvm_value_string(args,"add") == FVM_OK);
    CHECK(fvm_context_function_serve(source,1) == FVM_OK);
    CHECK(fvm_function_invoke(client,proxies[0],0,2,args,&result) == FVM_OK && result.number == 42);
    CHECK(fvm_function_invoke(client,proxies[1],0,1,args+1,&result) == FVM_OK && result.number == 42);
    CHECK(fvm_context_function_serve(source,0) == FVM_OK && remote_calls == 2);
    FVM_FREStatus event;
    for (unsigned i = 0; i < 2; ++i)
    {
        CHECK(fvm_fre_context_poll_status(first,&event) == FVM_OK);
        CHECK(!std::strcmp(event.code,"complete") && !std::strcmp(event.level,"broker"));
    }
    CHECK(fvm_fre_context_poll_status(other,&event) == FVM_NOT_FOUND);
    CHECK(fvm_fre_context_dispose(first) == FVM_OK && fvm_gc_collect(source,0) == FVM_OK);
    CHECK(fvm_broker_stats(broker,&stats) == FVM_OK && stats.exported_resources == 1);
    CHECK(fvm_context_function_serve(source,1) == FVM_OK);
    CHECK(fvm_function_invoke(client,proxies[0],0,2,args,&result) == FVM_NOT_FOUND);
    CHECK(fvm_function_invoke(client,proxies[1],0,1,args+1,&result) == FVM_NOT_FOUND);
    CHECK(fvm_function_invoke(client,proxies[2],0,2,args,&result) == FVM_OK && result.number == 42);
    CHECK(fvm_context_function_serve(source,0) == FVM_OK && remote_calls == 3);
    CHECK(fvm_fre_context_dispose(other) == FVM_OK && fvm_fre_extension_close(extension) == FVM_OK);
    CHECK(fvm_broker_stats(broker,&stats) == FVM_OK && stats.exported_resources == 0);
    for (unsigned i = 0; i < 3; ++i)
    {
        CHECK(fvm_gc_unpin(client,proxies[i]) == FVM_OK);
    }
    fvm_channel_release(channel);
    fvm_context_destroy(client);
    fvm_context_destroy(source);
    fvm_broker_stop(broker);
    fvm_broker_release(broker);
    std::puts("PASS FRE channel, broker calls, status and per-context revocation");
    return true;
}
#endif
