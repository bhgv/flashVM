/* Copyright (c) 2026 bhgv
 * [GC:] EN: Send checked method leases through an actual AVM2 guest to DisVM.
 * RU: Передать проверенные функции через настоящего гостя AVM2 в DisVM.
 */
#include "module-lease.h"
#include "../native_module/guest.hpp"
#include "../../src/capi/native_lease_bound.h"
#include "../../src/core/object_root_scope.hpp"
#include "../../src/standard/base_state.hpp"
#include "../../src/standard/movieclip_storage.hpp"
#include "flashvm/capability.h"
#include "flashvm/serialization.h"
#include "flashvm/air.h"
#include "flashvm/execution_mode.h"
#include "flashvm/exception.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/table.h"
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Styx lease:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;


#include "module-remote.inc"


/* [GC:] EN: Model an adapter trying to revoke its own group during dispatch.
 * RU: Смоделировать попытку адаптера отозвать свою группу из обработчика. */
FVM_Result reenter(FVM_Context *context, FVM_Object *, unsigned, const FVM_Value *,
    FVM_Value *result, void *data)
{
    FVM_Object *capture = static_cast<FVM_Object *>(data);
    fvm_value_boolean(result, fvm_native_lease_revoke_bound(context, reenter, capture) == FVM_INVALID_ARGUMENT);
    return FVM_OK;
}


/* [GC:] EN: Busy last member must protect earlier siblings. A named entry with
 * the same target and an unrelated capture must survive successful group close.
 * RU: Активный последний вызов защищает предыдущие привязки. При успешном
 * отзыве группы сохраняются именованный вызов и привязка с другим корнем. */
bool busy_group(FVM_Context *context, FVM_Object *capture)
{
    FVM_NativeLease a, b, named, other;
    FVM_Object *first, *second, *independent;
    FVM_Value value;
    CHECK(fvm_native_lease_create(context, reenter, capture, capture, &first, &a) == FVM_OK);
    FVM_ObjectRootScope keep_first(context, first);
    CHECK(fvm_native_lease_register(context, "named", 5, reenter, capture, capture, &named) == FVM_OK);
    CHECK(fvm_native_lease_create(context, reenter, capture, 0, &independent, &other) == FVM_OK);
    CHECK(fvm_native_lease_create(context, reenter, capture, capture, &second, &b) == FVM_OK);
    FVM_ObjectRootScope keep_second(context, second);
    CHECK(fvm_function_invoke(context, second, 0, 0, 0, &value) == FVM_OK && value.boolean);
    CHECK(fvm_function_invoke(context, first, 0, 0, 0, &value) == FVM_OK && value.boolean);
    CHECK(fvm_native_lease_revoke_bound(context, reenter, capture) == FVM_OK);
    CHECK(fvm_native_lease_revoke(context, a) == FVM_NOT_FOUND);
    CHECK(fvm_native_lease_revoke(context, b) == FVM_NOT_FOUND);
    CHECK(fvm_native_lease_revoke(context, named) == FVM_OK);
    CHECK(fvm_native_lease_revoke(context, other) == FVM_OK);
    return true;
}


/* [GC:] EN: In one guest, retain the first proxy only through its leases,
 * compare another binding of the same path and verify selective unload.
 * RU: В одном госте удерживать первый прокси только привязками, сравнить
 * вторую привязку того же пути и проверить выборочную выгрузку. */
bool exercise(FVM_Context *context, unsigned char version, const FVM_StyxRpcLoadSpec *spec, FVM_Object *foreign)
{
    const Bytes movie = film(version);
    FVM_Object *root = 0;
    CHECK((version == 51 ? fvm_air_load_memory(context, FVM_AIR_51, &movie[0], movie.size()) :
        fvm_load_memory(context, &movie[0], movie.size())) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK);
    CHECK(fvm_movieclip_advance(context, root, 1) == FVM_OK);
    CHECK(busy_group(context, root));
    FVM_Value first, second, result, value;
    FVM_Object *saved = root, *copy = 0, *other = 0, *managed = 0;
    FVM_NativeLease a = 37, b = 0, c = 0, d = 0;
    CHECK(fvm_styxrpc_module_lease(context, foreign, "next", &saved, &a) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_styxrpc_module_unload(context, foreign) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_styxrpc_module_lease(context, root, "next", &saved, &a) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_styxrpc_module_load(context, spec, &first) == FVM_OK);
    CHECK(fvm_styxrpc_module_lease(context, first.object, "", &saved, &a) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_styxrpc_module_lease(context, first.object, "next", 0, &a) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_styxrpc_module_lease(context, first.object, "next", &saved, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_styxrpc_module_lease(context, first.object, "Next", &saved, &a) == FVM_NOT_FOUND);
    CHECK(fvm_styxrpc_module_lease(context, first.object, "nex", &saved, &a) == FVM_NOT_FOUND);
    CHECK(a == 37 && saved == root);
    CHECK(fvm_styxrpc_module_lease(context, first.object, "next", &saved, &a) == FVM_OK);
    FVM_ObjectRootScope keep_saved(context, saved);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    value = number(100);
    CHECK(fvm_object_set(context, first.object, "next", &value) == FVM_OK);
    CHECK(fvm_styxrpc_module_lease(context, first.object, "next", &copy, &b) == FVM_OK);
    FVM_ObjectRootScope keep_copy(context, copy);
    CHECK(saved != copy && a != b);
    CHECK(fvm_styxrpc_module_lease(context, first.object, "number", &managed, &d) == FVM_OK);
    FVM_ObjectRootScope keep_number(context, managed);
    CHECK(fvm_styxrpc_module_load(context, spec, &second) == FVM_OK);
    CHECK(fvm_styxrpc_module_lease(context, second.object, "next", &other, &c) == FVM_OK);
    FVM_ObjectRootScope keep_other(context, other);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    FVM_Value args[] = {object(saved), object(root), number(41)};
    CHECK(guest(root, Direct, args, result) == FVM_OK && result.type == FVM_VALUE_NUMBER && result.number == 42);
    args[2] = number(0);
    CHECK(guest(root, StaticCall, args, result) == FVM_EXCEPTION);
    CHECK(fvm_exception_get(context, &value) == FVM_OK && value.type == FVM_VALUE_STRING);
    CHECK(!std::strcmp(value.string, "Styx RPC remote function failed") && fvm_exception_clear(context) == FVM_OK);
    args[2] = number(-10);
    CHECK(guest(root, Direct, args, result) == FVM_OK && result.number == -9);
    CHECK(fvm_native_lease_revoke(context, a) == FVM_OK);
    CHECK(guest(root, Direct, args, result) == FVM_NOT_FOUND);
    args[0] = object(copy);
    CHECK(guest(root, StaticCall, args, result) == FVM_OK && result.number == -9);
    FVM_Value pair[2];
    fvm_value_number(pair, -12.5);
    CHECK(fvm_value_string(pair + 1, "native") == FVM_OK);
    FVM_Object *array = 0;
    CHECK(fvm_array_create_like(context, 0, 2, &array, true) == FVM_OK);
    FVM_ObjectRootScope keep_array(context, array);
    CHECK(fvm_array_store_own(context, array, 0, pair[0]) == FVM_OK);
    CHECK(fvm_array_store_own(context, array, 1, pair[1]) == FVM_OK);
    const FVM_Value apply[] = {object(managed), object(root), object(array)};
    CHECK(guest(root, StaticApply, apply, result) == FVM_OK && result.type == FVM_VALUE_OBJECT);
    CHECK(fvm_object_get(context, result.object, "0", &value) == FVM_OK && value.number == -12.5);
    CHECK(fvm_object_get(context, result.object, "1", &value) == FVM_OK && value.type == FVM_VALUE_STRING &&
        !std::strcmp(value.string, "native"));
    FVM_ObjectRootScope keep_first(context, first.object);
    CHECK(fvm_styxrpc_module_unload(context, first.object) == FVM_OK);
    CHECK(fvm_styxrpc_module_unload(context, first.object) == FVM_NOT_FOUND);
    CHECK(fvm_styxrpc_module_lease(context, first.object, "next", &saved, &a) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_lease_revoke(context, b) == FVM_NOT_FOUND);
    CHECK(fvm_native_lease_revoke(context, d) == FVM_NOT_FOUND);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(guest(root, Direct, args, result) == FVM_NOT_FOUND);
    CHECK(guest(root, StaticApply, apply, result) == FVM_NOT_FOUND);
    args[0] = object(other);
    CHECK(guest(root, Direct, args, result) == FVM_OK && result.number == -9);
    CHECK(fvm_styxrpc_module_unload(context, second.object) == FVM_OK);
    CHECK(fvm_native_lease_revoke(context, c) == FVM_NOT_FOUND);
    return true;
}
}


/* EN/RU: See module-lease.h. / См. module-lease.h. */
extern "C" int test_module_leases(const FVM_StyxRpcLoadSpec *spec, FVM_Object *foreign)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 0;
    }
    bool ok = true;
#ifdef OS_PORTS
    ok = broker_session(runtime,spec);
#endif
    for (unsigned i = 0; i < 4 && ok; ++i)
    {
        const FVM_ExecutionMode mode = i % 2 ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
        if (mode == FVM_EXECUTION_JIT && !fvm_jit_available())
        {
            continue;
        }
        FVM_Context *context = 0;
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        const unsigned char version = i < 2 ? 9 : 51;
        ok = fvm_context_create(runtime, &context) == FVM_OK &&
            fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
            fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
            exercise(context, version, spec, foreign) && fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                stats.interpreter_entries && !stats.native_entries);
        if (context)
        {
            fvm_context_destroy(context);
        }
        std::printf("Styx AVM2 SWF%u mode=%d %s\n", version, mode, ok ? "PASS" : "FAIL");
    }
    fvm_runtime_destroy(runtime);
    return ok;
}
