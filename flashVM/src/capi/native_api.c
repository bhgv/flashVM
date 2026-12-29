/* Copyright (c) 2026 bhgv
 * EN: Query the fixed local native function table using existing C API entries.
 * RU: Запросить фиксированную локальную таблицу существующих функций C API.
 */
#include "flashvm/native_api.h"
#include "flashvm/native_lease.h"
#include <string.h>


/* EN/RU: Public contract in native_api.h. / Публичный договор в native_api.h. */
FVM_Result fvm_native_api_query(unsigned long requested_version,
    unsigned long required_core_abi, FVM_NativeApiV1 *out)
{
    FVM_NativeApiV1 table;
    if (!out || out->struct_size != sizeof(table))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (requested_version != FVM_NATIVE_API_VERSION_1 ||
        required_core_abi != fvm_abi_version())
    {
        return FVM_UNSUPPORTED;
    }

    /* EN: Prepare the whole table before publishing. No pointer is a remote handle.
     * RU: Подготовить всю таблицу до публикации. Ни один указатель не является удалённым handle. */
    memset(&table, 0, sizeof(table));
    table.struct_size = sizeof(table);
    table.version = FVM_NATIVE_API_VERSION_1;
    table.core_abi = required_core_abi;
    table.value_undefined = fvm_value_undefined;
    table.value_number = fvm_value_number;
    table.value_boolean = fvm_value_boolean;
    table.value_string_bytes = fvm_value_string_bytes;
    table.object_create = fvm_object_create;
    table.object_get_bytes = fvm_object_get_bytes;
    table.object_set_bytes = fvm_object_set_bytes;
    table.get_global_bytes = fvm_get_global_bytes;
    table.set_global_bytes = fvm_set_global_bytes;
    table.register_function_rooted_bytes = fvm_register_function_rooted_bytes;
    table.call_bytes = fvm_call_bytes;
    table.function_create_native = fvm_function_create_native;
    table.function_invoke = fvm_function_invoke;
    table.gc_pin = fvm_gc_pin;
    table.gc_unpin = fvm_gc_unpin;
    table.gc_roots_begin = fvm_gc_roots_begin;
    table.gc_roots_add = fvm_gc_roots_add;
    table.gc_roots_end = fvm_gc_roots_end;
    table.stack_register_cfunction_bytes = fvm_stack_register_cfunction_bytes;
    table.stack_context = fvm_stack_context;
    table.stack_size = fvm_stack_size;
    table.stack_get = fvm_stack_get;
    table.stack_push = fvm_stack_push;
    table.stack_settop = fvm_stack_settop;
    table.stack_checknumber = fvm_stack_checknumber;
    table.stack_pushnumber = fvm_stack_pushnumber;
    table.stack_checkstring_bytes = fvm_stack_checkstring_bytes;
    table.stack_pushstring_bytes = fvm_stack_pushstring_bytes;
    table.stack_newtable = fvm_stack_newtable;
    table.stack_getfield_bytes = fvm_stack_getfield_bytes;
    table.stack_setfield_bytes = fvm_stack_setfield_bytes;
    table.stack_getglobal_bytes = fvm_stack_getglobal_bytes;
    table.stack_setglobal_bytes = fvm_stack_setglobal_bytes;
    *out = table;
    return FVM_OK;
}


/* EN/RU: Public contract in native_lease.h / Договор в native_lease.h. */
FVM_Result fvm_native_api_query_v2(unsigned long version, unsigned long required_core_abi, FVM_NativeApiV2 *out)
{
    FVM_NativeApiV2 table;
    FVM_Result status;
    if (!out || out->struct_size != sizeof(table))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (version != FVM_NATIVE_API_VERSION_2)
    {
        return FVM_UNSUPPORTED;
    }
    memset(&table, 0, sizeof(table));
    table.struct_size = sizeof(table);
    table.version = version;
    table.v1.struct_size = sizeof(table.v1);
    status = fvm_native_api_query(FVM_NATIVE_API_VERSION_1, required_core_abi, &table.v1);
    if (status != FVM_OK)
    {
        return status;
    }
    table.lease_register = fvm_native_lease_register;
    table.lease_revoke = fvm_native_lease_revoke;
    *out = table;
    return FVM_OK;
}


/* EN/RU: Public contract in native_lease.h / Договор в native_lease.h. */
FVM_Result fvm_native_api_query_v3(unsigned long version, unsigned long required_core_abi, FVM_NativeApiV3 *out)
{
    FVM_NativeApiV3 table;
    FVM_Result status;
    if (!out || out->struct_size != sizeof(table))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (version != FVM_NATIVE_API_VERSION_3)
    {
        return FVM_UNSUPPORTED;
    }
    memset(&table, 0, sizeof(table));
    table.struct_size = sizeof(table);
    table.version = version;
    table.v2.struct_size = sizeof(table.v2);
    status = fvm_native_api_query_v2(FVM_NATIVE_API_VERSION_2, required_core_abi, &table.v2);
    if (status != FVM_OK)
    {
        return status;
    }
    table.lease_revoke_many = fvm_native_lease_revoke_many;
    *out = table;
    return FVM_OK;
}
