/* Copyright (c) 2026 bhgv
 * EN: Trusted C89 test module with no link-time dependencies on the VM.
 * RU: Доверенный тестовый модуль C89 без зависимости от VM при линковке.
 */
#include "contract.h"


/* [GC:] EN: The second callback tries to detach both registrations through
 * the host. The owner must reject the entire batch while this call is active.
 * RU: Второй обработчик через хост пытается отозвать обе регистрации.
 * Владелец должен отклонить всю группу, пока вызов выполняется. */
static FVM_Result add(FVM_Context *context, FVM_Object *self, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *userdata)
{
    Fixture *state = (Fixture *)userdata;
    (void)self;
    if (argc != 1 || argv[0].type != FVM_VALUE_NUMBER ||
        state->api.lease_revoke_many(context, state->tokens, 2) != FVM_INVALID_ARGUMENT)
    {
        return FVM_ERROR;
    }
    state->api.v2.v1.value_number(out, argv[0].number + 40);
    ++state->calls;
    return FVM_OK;
}


/* [GC:] EN: Use only host-provided addresses. Roll back the first lease on error.
 * RU: Использовать только адреса хоста. При ошибке снять первую регистрацию. */
static FVM_Result install(FVM_Context *context, Fixture *state)
{
    FVM_NativeApiV3 *table = &state->api;
    FVM_NativeApiV2 *api = &table->v2;
    FVM_Result status;
    if (table->struct_size != sizeof(*table) || table->version != FVM_NATIVE_API_VERSION_3 ||
        !table->lease_revoke_many || api->struct_size != sizeof(*api) || api->version != FVM_NATIVE_API_VERSION_2 ||
        api->v1.version != FVM_NATIVE_API_VERSION_1 || api->v1.struct_size != sizeof(api->v1) ||
        api->v1.core_abi != FVM_ABI_VERSION)
    {
        return FVM_UNSUPPORTED;
    }
    status = api->lease_register(context, "first", 5, add, state, NULL, state->tokens);
    if (status == FVM_OK)
    {
        status = api->lease_register(context, "second", 6, add, state, NULL, state->tokens + 1);
        if (status != FVM_OK)
        {
            api->lease_revoke(context, state->tokens[0]);
        }
    }
    return status;
}


/* EN: Export data so the host need not convert object and function pointers.
 * RU: Экспортировать данные без преобразования указателей на функции и объекты. */
const Module flashvm_unload_fixture = {install};
