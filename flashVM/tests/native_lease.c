/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise v2 revocation exclusively through the public host ABI.
 * RU: Проверить отзыв v2 исключительно через открытый ABI хоста.
 */
#include "flashvm/capability.h"
#include "flashvm/serialization.h"
#include "flashvm/native_lease.h"
#include "flashvm/userdata.h"
#include "flashvm/standard.h"
#include <stdio.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "Lease line %d: %s\n", __LINE__, #test); return 0; } } while (0)

static FVM_NativeApiV2 api; /* Negotiated entry points / Согласованные точки входа. */


/* EN: Host-owned state. RU: Состояние хоста. */
typedef struct Host
{
    FVM_NativeLease lease; /* Current registration / Текущая регистрация. */
    unsigned int calls;    /* Host entries / Входы в хост. */
    unsigned int freed;    /* Captures finalized / Освобождено корней. */
    double marker;         /* Distinct return value / Различимый результат. */
} Host;


/* EN: Count capture finalization. RU: Посчитать освобождения корня. */
static void collected(void *userdata)
{
    Host *host = (Host *)userdata;
    ++host->freed;
}


/* [GC:] EN: Reject self-revocation including nested entry, then return an identifying number.
 * RU: Проверить запрет самоотзыва при вложенном входе и вернуть отличительное число. */
static FVM_Result callback(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *userdata)
{
    Host *host = (Host *)userdata;
    (void)receiver;
    (void)argv;
    ++host->calls;
    if (host->freed || api.lease_revoke(context, host->lease) != FVM_INVALID_ARGUMENT)
    {
        return FVM_ERROR;
    }
    if (argc && (api.v1.call_bytes(context, "Ex\0t", 4, 0, NULL, out) != FVM_OK ||
        api.lease_revoke(context, host->lease) != FVM_INVALID_ARGUMENT))
    {
        return FVM_ERROR;
    }
    api.v1.value_number(out, host->marker);
    return FVM_OK;
}


/* [GC:] EN: Register one counted name retaining a finalizable object.
 * RU: Зарегистрировать имя явной длины с удержанием объекта с финализатором. */
static int install(FVM_Context *context, Host *host, const char *name)
{
    FVM_Object *capture = NULL;
    CHECK(api.v1.object_create(context, &capture) == FVM_OK);
    CHECK(fvm_userdata_attach(context, capture, host, collected) == FVM_OK);
    CHECK(api.lease_register(context, name, 4, callback, host, capture, &host->lease) == FVM_OK);
    CHECK(host->lease != 0);
    return 1;
}


/* [GC:] EN: Keep a private capture alive and reject a partial or foreign bind.
 * RU: Сохранить локальный корень и отвергнуть неполную или чужую привязку. */
static int unnamed(FVM_Context *owner, FVM_Object *foreign)
{
    Host host = {77, 0, 0, 45};
    FVM_Object *function = foreign;
    FVM_Object *capture = NULL;
    FVM_Value result;
    CHECK(fvm_native_lease_create(owner, callback, &host, foreign, &function, &host.lease) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_lease_create(owner, NULL, &host, NULL, &function, &host.lease) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_lease_create(owner, callback, &host, NULL, NULL, &host.lease) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_lease_create(owner, callback, &host, NULL, &function, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(function == foreign && host.lease == 77);
    CHECK(api.v1.object_create(owner, &capture) == FVM_OK);
    CHECK(fvm_userdata_attach(owner, capture, &host, collected) == FVM_OK);
    CHECK(fvm_native_lease_create(owner, callback, &host, capture, &function, &host.lease) == FVM_OK);
    CHECK(api.v1.gc_pin(owner, function) == FVM_OK && fvm_gc_collect(owner, NULL) == FVM_OK && !host.freed);
    CHECK(api.v1.function_invoke(owner, function, NULL, 0, NULL, &result) == FVM_OK && result.number == 45);
    CHECK(api.lease_revoke(owner, host.lease) == FVM_OK && fvm_gc_collect(owner, NULL) == FVM_OK);
    CHECK(api.v1.function_invoke(owner, function, NULL, 0, NULL, &result) == FVM_NOT_FOUND);
    CHECK(host.freed == 1 && host.calls == 1 && api.v1.gc_unpin(owner, function) == FVM_OK);
    return 1;
}


/* [GC:] EN: Revoke a displaced function and then the current generation.
 * RU: Отозвать вытесненную функцию, затем текущую регистрацию. */
static int scenario(FVM_Runtime *runtime, int legacy)
{
    static const unsigned char movie[] = {'F','W','S',6,16,0,0,0,8,0,0,12,1,0,0,0};
    FVM_Context *owner = NULL;
    FVM_Context *other = NULL;
    Host first = {0,0,0,41};
    Host second = {0,0,0,42};
    Host pending = {0,0,0,43};
    FVM_Value saved, newer, out, argument;
    FVM_NativeLease invalid = 77;
    FVM_Result absent;
    FVM_Object *foreign = NULL;
    CHECK(fvm_context_create(runtime, &owner) == FVM_OK && fvm_context_create(runtime, &other) == FVM_OK);
    CHECK(!legacy || fvm_load_memory(owner, movie, sizeof(movie)) == FVM_OK);
    CHECK(fvm_standard_install(owner) == FVM_OK);
    CHECK(api.v1.object_create(other, &foreign) == FVM_OK);
    CHECK(unnamed(owner, foreign));
    CHECK(api.lease_register(owner, "test", 4, callback, NULL, foreign, &invalid) == FVM_INVALID_ARGUMENT);
    CHECK(invalid == 77 && api.lease_revoke(owner, 0) == FVM_INVALID_ARGUMENT);
    absent = api.v1.call_bytes(owner, "Ex\0t", 4, 0, NULL, &out);
    CHECK(absent != FVM_OK);
    CHECK(install(owner, &first, "Ex\0t"));
    CHECK(api.v1.get_global_bytes(owner, "Ex\0t", 4, &saved) == FVM_OK && saved.type == FVM_VALUE_OBJECT);
    CHECK(api.v1.gc_pin(owner, saved.object) == FVM_OK);
    api.v1.value_boolean(&argument, 1);
    CHECK(api.v1.call_bytes(owner, "Ex\0t", 4, 1, &argument, &out) == FVM_OK && out.number == 41);
    CHECK(first.calls == 2 && api.lease_revoke(other, first.lease) == FVM_NOT_FOUND);
    CHECK(install(owner, &second, legacy ? "eX\0T" : "Ex\0t"));
    CHECK(first.lease != second.lease && fvm_gc_collect(owner, NULL) == FVM_OK && !first.freed && !second.freed);
    CHECK(api.v1.get_global_bytes(owner, "Ex\0t", 4, &newer) == FVM_OK && newer.type == FVM_VALUE_OBJECT);
    CHECK(newer.object != saved.object && api.v1.gc_pin(owner, newer.object) == FVM_OK);
    CHECK(api.v1.function_invoke(owner, saved.object, NULL, 0, NULL, &out) == FVM_OK && out.number == 41);
    CHECK(api.lease_revoke(owner, first.lease) == FVM_OK && api.lease_revoke(owner, first.lease) == FVM_NOT_FOUND);
    CHECK(fvm_gc_collect(owner, NULL) == FVM_OK && first.freed == 1 && !second.freed);
    CHECK(api.v1.function_invoke(owner, saved.object, NULL, 0, NULL, &out) == FVM_NOT_FOUND);
    CHECK(first.calls == 3 && api.v1.call_bytes(owner, "Ex\0t", 4, 0, NULL, &out) == FVM_OK && out.number == 42);
    CHECK(api.lease_revoke(owner, second.lease) == FVM_OK);
    CHECK(api.v1.call_bytes(owner, "Ex\0t", 4, 0, NULL, &out) == absent);
    CHECK(api.v1.get_global_bytes(owner, "Ex\0t", 4, &out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED);
    CHECK(api.v1.function_invoke(owner, newer.object, NULL, 0, NULL, &out) == FVM_NOT_FOUND);
    CHECK(fvm_gc_collect(owner, NULL) == FVM_OK && second.freed == 1 && second.calls == 1);
    CHECK(api.v1.gc_unpin(owner, saved.object) == FVM_OK && api.v1.gc_unpin(owner, newer.object) == FVM_OK);
    CHECK(install(owner, &pending, "Ex\0t") && pending.lease != second.lease);
    CHECK(api.lease_revoke(owner, second.lease) == FVM_NOT_FOUND);
    fvm_context_destroy(other);
    fvm_context_destroy(owner);
    CHECK(pending.freed == 1 && !pending.calls);
    return 1;
}


/* [GC:] EN: Mix two contexts, a duplicate and a zero with an active prefix.
 * Check that every rejected batch preserves the roots and both generations.
 * RU: Смешать два контекста, повтор и ноль с верным префиксом. При каждом
 * отказе проверить сохранение корней и обеих регистраций. */
static int group(FVM_Runtime *runtime)
{
    FVM_Context *owner = NULL, *other = NULL;
    Host first = {0,0,0,11}, second = {0,0,0,12}, remote = {0,0,0,13};
#ifdef OS_PORTS
    FVM_ResourceBroker *broker = NULL;
    FVM_BrokerStats stats;
    FVM_Value current;
    char *uri = NULL;
#endif
    FVM_NativeLease batch[3];
    FVM_Value saved, out;
    CHECK(fvm_context_create(runtime, &owner) == FVM_OK && fvm_context_create(runtime, &other) == FVM_OK);
    CHECK(install(owner, &first, "same"));
    CHECK(api.v1.get_global_bytes(owner, "same", 4, &saved) == FVM_OK && saved.type == FVM_VALUE_OBJECT);
    CHECK(api.v1.gc_pin(owner, saved.object) == FVM_OK);
    CHECK(install(owner, &second, "same") && install(other, &remote, "same"));
#ifdef OS_PORTS
    CHECK(fvm_broker_start("127.0.0.1", "127.0.0.1", 0, &broker) == FVM_OK);
    CHECK(fvm_context_set_broker(owner, broker) == FVM_OK && fvm_context_function_transfer(owner, 1) == FVM_OK);
    CHECK(fvm_broker_export(owner, saved.object, &uri) == FVM_OK);
    fvm_serialized_free(uri);
    CHECK(api.v1.get_global_bytes(owner, "same", 4, &current) == FVM_OK && current.object != saved.object);
    CHECK(fvm_broker_export(owner, current.object, &uri) == FVM_OK);
    fvm_serialized_free(uri);
#endif
    batch[0] = first.lease;
    batch[1] = second.lease;
    batch[2] = remote.lease;
    CHECK(fvm_native_lease_revoke_many(owner, batch, 3) == FVM_NOT_FOUND);
    batch[2] = batch[0];
    CHECK(fvm_native_lease_revoke_many(owner, batch, 3) == FVM_INVALID_ARGUMENT);
    batch[2] = 0;
    CHECK(fvm_native_lease_revoke_many(owner, batch, 3) == FVM_INVALID_ARGUMENT);
#ifdef OS_PORTS
    CHECK(fvm_broker_stats(broker, &stats) == FVM_OK && stats.exported_resources == 2);
#endif
    CHECK(fvm_gc_collect(owner, NULL) == FVM_OK && !first.freed && !second.freed);
    CHECK(api.v1.function_invoke(owner, saved.object, NULL, 0, NULL, &out) == FVM_OK && out.number == 11);
    CHECK(api.v1.call_bytes(owner, "same", 4, 0, NULL, &out) == FVM_OK && out.number == 12);
    CHECK(fvm_native_lease_revoke_many(owner, batch, 2) == FVM_OK);
    CHECK(fvm_native_lease_revoke_many(owner, batch, 2) == FVM_NOT_FOUND);
#ifdef OS_PORTS
    CHECK(fvm_broker_stats(broker, &stats) == FVM_OK && !stats.exported_resources);
    CHECK(fvm_broker_export(owner, saved.object, &uri) == FVM_NOT_FOUND && !uri);
    fvm_broker_stop(broker);
    fvm_broker_release(broker);
#endif
    CHECK(fvm_gc_collect(owner, NULL) == FVM_OK && first.freed == 1 && second.freed == 1);
    CHECK(api.v1.function_invoke(owner, saved.object, NULL, 0, NULL, &out) == FVM_NOT_FOUND);
    CHECK(api.v1.gc_unpin(owner, saved.object) == FVM_OK);
    CHECK(api.v1.call_bytes(other, "same", 4, 0, NULL, &out) == FVM_OK && out.number == 13);
    fvm_context_destroy(owner);
    fvm_context_destroy(other);
    CHECK(remote.freed == 1 && first.calls == 1 && second.calls == 1 && remote.calls == 1);
    return 1;
}


/* EN: Negotiate v2, checking untouched outputs on mismatch.
 * RU: Согласовать v2 и проверить неизменность выходов при несовпадении. */
static int negotiate(void)
{
    FVM_NativeApiV2 before;
    memset(&api, 0, sizeof(api));
    api.struct_size = sizeof(api) - 1;
    CHECK(fvm_native_api_query_v2(2, fvm_abi_version(), &api) == FVM_INVALID_ARGUMENT);
    api.struct_size = sizeof(api);
    memcpy(&before, &api, sizeof(api));
    CHECK(fvm_native_api_query_v2(1, fvm_abi_version(), &api) == FVM_UNSUPPORTED);
    CHECK(fvm_native_api_query_v2(2, fvm_abi_version() + 1, &api) == FVM_UNSUPPORTED);
    CHECK(!memcmp(&before, &api, sizeof(api)));
    CHECK(fvm_native_api_query_v2(FVM_NATIVE_API_VERSION_2, fvm_abi_version(), &api) == FVM_OK);
    CHECK(api.version == 2 && api.v1.version == 1 && api.v1.core_abi == fvm_abi_version());
    return 1;
}


/* EN: The exact v3 size is mandatory. Verify failed queries preserve the whole
 * output including surrounding bytes; v1/v2 entry points remain available.
 * RU: Требуется точный размер v3. При отказе весь выход и соседние байты
 * неизменны; точки входа v1/v2 остаются доступны. */
static int negotiate_v3(void)
{
    struct Guarded
    {
        unsigned long prefix;
        FVM_NativeApiV3 table;
        unsigned long suffix;
    } guarded, before;
    FVM_NativeApiV3 *table = &guarded.table;
    memset(&guarded, 0xa5, sizeof(guarded));
    guarded.prefix = 0x1234UL;
    guarded.suffix = 0x5678UL;
    table->struct_size = sizeof(*table) - 1;
    memcpy(&before, &guarded, sizeof(guarded));
    CHECK(fvm_native_api_query_v3(3, FVM_ABI_VERSION, NULL) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_api_query_v3(3, FVM_ABI_VERSION, table) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&before, &guarded, sizeof(guarded)));
    table->struct_size = sizeof(*table) + 1;
    memcpy(&before, &guarded, sizeof(guarded));
    CHECK(fvm_native_api_query_v3(3, FVM_ABI_VERSION, table) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&before, &guarded, sizeof(guarded)));
    table->struct_size = sizeof(*table);
    memcpy(&before, &guarded, sizeof(guarded));
    CHECK(fvm_native_api_query_v3(2, FVM_ABI_VERSION, table) == FVM_UNSUPPORTED);
    CHECK(!memcmp(&before, &guarded, sizeof(guarded)));
    CHECK(fvm_native_api_query_v3(3, FVM_ABI_VERSION + 1, table) == FVM_UNSUPPORTED);
    CHECK(!memcmp(&before, &guarded, sizeof(guarded)));
    CHECK(fvm_native_api_query_v3(FVM_NATIVE_API_VERSION_3, FVM_ABI_VERSION, table) == FVM_OK);
    CHECK(guarded.prefix == 0x1234UL && guarded.suffix == 0x5678UL);
    CHECK(table->struct_size == sizeof(*table) && table->version == 3);
    CHECK(table->v2.struct_size == sizeof(table->v2) && table->v2.version == 2);
    CHECK(table->v2.v1.struct_size == sizeof(table->v2.v1) && table->v2.v1.version == 1);
    CHECK(table->v2.v1.core_abi == FVM_ABI_VERSION && table->v2.v1.call_bytes == api.v1.call_bytes);
    CHECK(table->v2.lease_register == api.lease_register && table->v2.lease_revoke == api.lease_revoke);
    CHECK(table->lease_revoke_many == fvm_native_lease_revoke_many);
    return 1;
}


/* EN: Repeat both name models. RU: Повторить обе модели имён. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    unsigned int i;
    if (!negotiate() || !negotiate_v3() || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    if (!group(runtime))
    {
        return 1;
    }
    for (i = 0; i < 128; ++i)
    {
        if (!scenario(runtime, i % 2))
        {
            return 1;
        }
    }
    fvm_runtime_destroy(runtime);
    puts("PASS native v2/v3 negotiation, single and batch revocation, captures, nested calls and 128 shutdowns");
    return 0;
}
