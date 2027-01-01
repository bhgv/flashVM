/* Copyright (c) 2027 bhgv
 * [GC:] EN: One function authority in front of two loads of a DisVM module.
 * RU: Две загрузки модуля DisVM с общим брокером функций.
 */
#ifdef OS_PORTS
/* [GC:] EN: Export distinct leases to client. Keep only the original session
 * on owner. Reclaim it before revocation or consuming a module handle.
 * RU: Экспортировать разные регистрации клиенту. Сеанс остаётся у владельца.
 * Перед отзывом или выгрузкой модуля вернуть кучу хосту. */
bool remote_modules(FVM_Context *owner, FVM_Context *client, FVM_ResourceBroker *broker,
    const FVM_StyxRpcLoadSpec *spec)
{
    CHECK(fvm_context_set_broker(owner,broker) == FVM_OK);
    CHECK(fvm_context_function_transfer(owner,1) == FVM_OK);
    FVM_Value modules[2], result;
    FVM_Object *methods[3], *proxies[3];
    FVM_NativeLease leases[3];
    FVM_BrokerStats stats;
    char *uri = 0;
    for (unsigned i = 0; i < 2; ++i)
    {
        CHECK(fvm_styxrpc_module_load(owner,spec,modules+i) == FVM_OK);
        CHECK(fvm_gc_pin(owner,modules[i].object) == FVM_OK);
    }
    for (unsigned i = 0; i < 3; ++i)
    {
        CHECK(fvm_styxrpc_module_lease(owner,modules[i/2].object,"next",methods+i,leases+i) == FVM_OK);
        CHECK(fvm_gc_pin(owner,methods[i]) == FVM_OK);
        CHECK(fvm_broker_export(owner,methods[i],&uri) == FVM_OK);
        const FVM_Result read = fvm_broker_import(client,uri,proxies+i);
        fvm_serialized_free(uri);
        CHECK(read == FVM_OK && fvm_gc_pin(client,proxies[i]) == FVM_OK);
    }
    CHECK(fvm_broker_stats(broker,&stats) == FVM_OK && stats.exported_resources == 3);
    FVM_Value input = number(41);
    CHECK(fvm_context_function_serve(owner,1) == FVM_OK);
    CHECK(fvm_function_invoke(client,proxies[0],0,1,&input,&result) == FVM_OK && result.number == 42);
    CHECK(fvm_context_function_serve(owner,0) == FVM_OK);
    CHECK(fvm_native_lease_revoke(owner,leases[0]) == FVM_OK);
    CHECK(fvm_broker_stats(broker,&stats) == FVM_OK && stats.exported_resources == 2);
    CHECK(fvm_broker_export(owner,methods[0],&uri) == FVM_NOT_FOUND && !uri);
    CHECK(fvm_styxrpc_module_unload(owner,modules[0].object) == FVM_OK);
    CHECK(fvm_broker_stats(broker,&stats) == FVM_OK && stats.exported_resources == 1);
    CHECK(fvm_gc_collect(owner,0) == FVM_OK && fvm_gc_collect(client,0) == FVM_OK);
    CHECK(fvm_context_function_serve(owner,1) == FVM_OK);
    CHECK(fvm_function_invoke(client,proxies[0],0,1,&input,&result) == FVM_NOT_FOUND);
    CHECK(fvm_function_invoke(client,proxies[1],0,1,&input,&result) == FVM_NOT_FOUND);
    CHECK(fvm_function_invoke(client,proxies[2],0,1,&input,&result) == FVM_OK && result.number == 42);
    CHECK(fvm_context_function_serve(owner,0) == FVM_OK);
    CHECK(fvm_styxrpc_module_unload(owner,modules[1].object) == FVM_OK);
    CHECK(fvm_broker_stats(broker,&stats) == FVM_OK && stats.exported_resources == 0);
    for (unsigned i = 0; i < 3; ++i)
    {
        CHECK(fvm_gc_unpin(owner,methods[i]) == FVM_OK && fvm_gc_unpin(client,proxies[i]) == FVM_OK);
    }
    CHECK(fvm_gc_unpin(owner,modules[0].object) == FVM_OK && fvm_gc_unpin(owner,modules[1].object) == FVM_OK);
    return true;
}


/* [GC:] EN: Own both heaps and the loopback broker across all failures.
 * RU: При любом исходе закрыть обе кучи и локальный брокер. */
bool broker_session(FVM_Runtime *runtime, const FVM_StyxRpcLoadSpec *spec)
{
    FVM_ResourceBroker *broker = 0;
    FVM_Context *owner = 0, *client = 0;
    CHECK(fvm_broker_start("127.0.0.1","127.0.0.1",0,&broker) == FVM_OK);
    bool ok = fvm_context_create(runtime,&owner) == FVM_OK &&
        fvm_context_create(runtime,&client) == FVM_OK && remote_modules(owner,client,broker,spec);
    if (client)
    {
        fvm_context_destroy(client);
    }
    if (owner)
    {
        fvm_context_destroy(owner);
    }
    fvm_broker_stop(broker);
    fvm_broker_release(broker);
    std::printf("Styx broker and DisVM module lifetime %s\n",ok ? "PASS" : "FAIL");
    return ok;
}
#endif
