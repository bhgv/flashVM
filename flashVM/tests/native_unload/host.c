/* Copyright (c) 2026 bhgv
 * [GC:] EN: Load the trusted test module from a build-supplied path. Keep saved
 * functions across dlclose, GC and reloads in one interpreter/JIT context.
 * RU: Загрузить доверенный тестовый модуль по пути сборки. Удерживать функции
 * при dlclose, GC и повторных загрузках в одном контексте интерпретатора/JIT.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1 /* RTLD_NOLOAD on glibc / RTLD_NOLOAD в glibc. */
#endif
#include "runner.h"
#include "flashvm/jit.h"
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "unload:%d: %s\n", __LINE__, #test); return 0; } } while (0)


/* [GC:] EN: Run the same CallFunction on every reload and check real engine
 * entries. Push the result name, argument 2, count 1 and function name.
 * RU: Запускать тот же CallFunction после загрузки и сверять входы движка.
 * Поместить имя результата, аргумент 2, число аргументов 1 и имя функции. */
int native_unload_execute(FVM_Context *context, Fixture *state, FVM_ExecutionMode mode, int revoked)
{
    static const unsigned char code[] = {
        0x96,3,0,0,'r',0,
        0x96,5,0,7,2,0,0,0,
        0x96,5,0,7,1,0,0,0,
        0x96,8,0,0,'s','t','o','r','e','d',0,
        0x3d,0x1d,0
    };
    FVM_ExecutionStats before, after;
    FVM_Value result;
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    state->api.v2.v1.value_undefined(&result);
    CHECK(state->api.v2.v1.set_global_bytes(context, "r", 1, &result) == FVM_OK);
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    CHECK(fvm_execution_get_stats(context, &before) == FVM_OK);
    CHECK(fvm_avm1_execute(context, code, sizeof(code)) == (revoked ? FVM_NOT_FOUND : FVM_OK));
    CHECK(state->api.v2.v1.get_global_bytes(context, "r", 1, &result) == FVM_OK);
    CHECK(revoked ? result.type == FVM_VALUE_UNDEFINED : result.type == FVM_VALUE_NUMBER && result.number == 42);
    CHECK(fvm_execution_get_stats(context, &after) == FVM_OK);
    CHECK(after.fallbacks == before.fallbacks);
    CHECK(mode == FVM_EXECUTION_JIT ? after.native_entries > before.native_entries :
        after.interpreter_entries > before.interpreter_entries);
    return 1;
}


/* [GC:] EN: Verify rollback, revocation and stale wrappers with no code mapped
 * at the original callback address. Keep the latest wrapper across a reload.
 * RU: Проверить откат, отзыв и старые ссылки после выгрузки кода обработчика.
 * Оставить последнюю ссылку до следующей загрузки. */
static int exercise(FVM_Context *context, const char *path, Fixture *state, void **handle)
{
    FVM_NativeApiV1 *api = &state->api.v2.v1;
    FVM_NativeLease old = 0;
    FVM_Object *prior = NULL;
    unsigned int i;
    CHECK(state->api.lease_revoke_many(context, NULL, 0) == FVM_OK);
    CHECK(state->api.lease_revoke_many(context, NULL, 1) == FVM_INVALID_ARGUMENT);
    for (i = 0; i < 32; ++i)
    {
        const Module *module;
        FVM_NativeLease bad[2];
        FVM_Value first, second, result, input;
        state->calls = 0;
        *handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
        CHECK(*handle);
        module = (const Module *)dlsym(*handle, "flashvm_unload_fixture");
        CHECK(module);
        if (!i)
        {
            Fixture invalid;
            memset(&invalid, 0, sizeof(invalid));
            invalid.api = state->api;
            invalid.api.version = FVM_NATIVE_API_VERSION_2;
            CHECK(module->install(context, &invalid) == FVM_UNSUPPORTED);
            invalid.api = state->api;
            invalid.api.lease_revoke_many = NULL;
            CHECK(module->install(context, &invalid) == FVM_UNSUPPORTED);
            invalid.api = state->api;
            invalid.api.v2.v1.core_abi = FVM_ABI_VERSION + 1;
            CHECK(module->install(context, &invalid) == FVM_UNSUPPORTED);
            CHECK(!invalid.tokens[0] && !invalid.tokens[1] && !invalid.calls);
        }
        CHECK(module->install(context, state) == FVM_OK);
        CHECK(native_unload_workers(context, module, state));
        if (prior)
        {
            CHECK(api->function_invoke(context, prior, NULL, 0, NULL, &result) == FVM_NOT_FOUND);
            CHECK(api->gc_unpin(context, prior) == FVM_OK);
        }
        CHECK(api->get_global_bytes(context, "first", 5, &first) == FVM_OK && first.type == FVM_VALUE_OBJECT);
        CHECK(api->gc_pin(context, first.object) == FVM_OK);
        CHECK(api->get_global_bytes(context, "second", 6, &second) == FVM_OK && second.type == FVM_VALUE_OBJECT);
        CHECK(api->gc_pin(context, second.object) == FVM_OK);
        bad[0] = state->tokens[0];
        bad[1] = bad[0];
        CHECK(state->api.lease_revoke_many(context, bad, 2) == FVM_INVALID_ARGUMENT);
        bad[1] = old;
        CHECK(state->api.lease_revoke_many(context, bad, 2) == (old ? FVM_NOT_FOUND : FVM_INVALID_ARGUMENT));
        CHECK(api->set_global_bytes(context, "stored", 6, &second) == FVM_OK);
        CHECK(native_unload_execute(context, state, FVM_EXECUTION_INTERPRETER, 0));
        if (fvm_jit_available())
        {
            CHECK(native_unload_execute(context, state, FVM_EXECUTION_JIT, 0));
        }
        api->value_number(&input, 2);
        CHECK(api->call_bytes(context, "first", 5, 1, &input, &result) == FVM_OK);
        CHECK(result.type == FVM_VALUE_NUMBER && result.number == 42);
        CHECK(state->calls == (fvm_jit_available() ? 3U : 2U));
        CHECK(state->api.lease_revoke_many(context, state->tokens, 2) == FVM_OK);
        CHECK(dlclose(*handle) == 0);
        *handle = NULL;
#ifdef RTLD_NOLOAD
        *handle = dlopen(path, RTLD_NOLOAD | RTLD_NOW);
        CHECK(!*handle);
#endif
        CHECK(fvm_gc_collect(context, NULL) == FVM_OK);
        CHECK(native_unload_execute(context, state, FVM_EXECUTION_INTERPRETER, 1));
        if (fvm_jit_available())
        {
            CHECK(native_unload_execute(context, state, FVM_EXECUTION_JIT, 1));
        }
        CHECK(api->function_invoke(context, first.object, NULL, 1, &input, &result) == FVM_NOT_FOUND);
        CHECK(api->function_invoke(context, second.object, NULL, 1, &input, &result) == FVM_NOT_FOUND);
        CHECK(api->gc_unpin(context, first.object) == FVM_OK);
        old = state->tokens[1];
        prior = second.object;
    }
    CHECK(api->gc_unpin(context, prior) == FVM_OK && fvm_gc_collect(context, NULL) == FVM_OK);
    return 1;
}


/* [GC:] EN: On failure destroy the context before closing any remaining handle.
 * RU: При отказе сначала уничтожить контекст, затем закрыть оставшийся модуль. */
int main(int argc, char **argv)
{
    Fixture state;
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *context = NULL;
    void *handle = NULL;
    int ok;
    memset(&state, 0, sizeof(state));
    state.api.struct_size = sizeof(state.api);
    if (argc != 2 || fvm_native_api_query_v3(FVM_NATIVE_API_VERSION_3, FVM_ABI_VERSION, &state.api) != FVM_OK ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    ok = fvm_context_create(runtime, &context) == FVM_OK && exercise(context, argv[1], &state, &handle);
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (handle)
    {
        dlclose(handle);
    }
    fvm_runtime_destroy(runtime);
    printf("v3 table: 32 module reloads, 64 active workers and 32 cancellations with JIT=%d: %s\n", fvm_jit_available(), ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
