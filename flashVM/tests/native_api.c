/* Copyright (c) 2026 bhgv
 * [GC:] EN: Negotiate local API v1 and call existing rooted and Lua-like
 * registrations through host, interpreter and real JIT entries.
 * RU: Согласовать локальный API v1 и вызвать прежние rooted и Lua-подобные
 * регистрации через хост, интерпретатор и реальные входы JIT.
 */
#include "flashvm/native_api.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "native_api:%d: %s\n", __LINE__, #condition); return 0; } } while (0) /* Report and fail / Сообщить и завершить. */

static FVM_NativeApiV1 Api; /* Table copied at startup / Таблица, скопированная при запуске. */
static unsigned NativeCalls; /* Successful native calls / Успешные нативные вызовы. */
static unsigned StackCalls; /* Successful stack calls / Успешные вызовы стека. */


/* EN: Test size and version negotiation and transactional error results.
 * RU: Проверить согласование размеров и версий, неизменность результата. */
static int negotiate(void)
{
    unsigned char original[sizeof(Api)];
    memset(&Api, 0, sizeof(Api));
    Api.struct_size = sizeof(Api) - 1U;
    memcpy(original, &Api, sizeof(Api));
    CHECK(fvm_native_api_query(FVM_NATIVE_API_VERSION_1, FVM_ABI_VERSION, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_api_query(FVM_NATIVE_API_VERSION_1, FVM_ABI_VERSION, &Api) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(original, &Api, sizeof(Api)));
    Api.struct_size = sizeof(Api);
    memcpy(original, &Api, sizeof(Api));
    CHECK(fvm_native_api_query(0, FVM_ABI_VERSION, &Api) == FVM_UNSUPPORTED);
    CHECK(!memcmp(original, &Api, sizeof(Api)));
    CHECK(fvm_native_api_query(FVM_NATIVE_API_VERSION_1, FVM_ABI_VERSION + 1U, &Api) == FVM_UNSUPPORTED);
    CHECK(!memcmp(original, &Api, sizeof(Api)));
    CHECK(fvm_native_api_query(FVM_NATIVE_API_VERSION_1, FVM_ABI_VERSION, &Api) == FVM_OK);
    CHECK(Api.struct_size == sizeof(Api) && Api.version == FVM_NATIVE_API_VERSION_1 &&
        Api.core_abi == fvm_abi_version());
    CHECK(Api.value_number == fvm_value_number && Api.call_bytes == fvm_call_bytes &&
        Api.register_function_rooted_bytes == fvm_register_function_rooted_bytes &&
        Api.stack_register_cfunction_bytes == fvm_stack_register_cfunction_bytes &&
        Api.gc_roots_add == fvm_gc_roots_add);
    return 1;
}


/* [GC:] EN: Native callback reads its same-context rooted capture in userdata;
 * add one numeric argument and return a Number. No managed pointers escape.
 * RU: Native callback читает корень своего контекста в userdata; сложить
 * с одним числовым аргументом, вернуть Number. Управляемые указатели не уходят. */
static FVM_Result add_native(FVM_Context *context, FVM_Object *self,
    unsigned int argc, const FVM_Value *argv, FVM_Value *result, void *userdata)
{
    FVM_Value bias;
    FVM_Object *capture = (FVM_Object *)userdata;
    (void)self;
    if (argc != 1 || argv[0].type != FVM_VALUE_NUMBER ||
        Api.object_get_bytes(context, capture, "bias", 4, &bias) != FVM_OK ||
        bias.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Api.value_number(result, bias.number + argv[0].number);
    ++NativeCalls;
    return FVM_OK;
}


/* EN: Lua-like stack callback reads two Number entries and pushes one sum.
 * RU: Lua-подобный callback читает два Number и помещает одну сумму. */
static int add_stack(FVM_Stack *stack)
{
    double first;
    double second;
    if (Api.stack_size(stack) != 2 || !Api.stack_context(stack) ||
        Api.stack_checknumber(stack, 1, &first) != FVM_OK ||
        Api.stack_checknumber(stack, 2, &second) != FVM_OK ||
        Api.stack_pushnumber(stack, first + second) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ++StackCalls;
    return 1;
}


/* [GC:] EN: Register two callbacks in context and exercise native lookup,
 * capture survival across collection and rejected foreign capture registration.
 * RU: Зарегистрировать два callback в context, проверить нативный поиск,
 * удержание capture при сборке и отказ при регистрации чужого capture. */
static int install(FVM_Context *context, FVM_Context *other)
{
    FVM_Object *capture = 0;
    FVM_Value args[2];
    FVM_Value result;
    FVM_GCRootScope *scope = 0;
    CHECK(Api.object_create(context, &capture) == FVM_OK);
    CHECK(Api.gc_roots_begin(context, &scope) == FVM_OK);
    Api.value_undefined(&result);
    result.type = FVM_VALUE_OBJECT;
    result.object = capture;
    CHECK(Api.gc_roots_add(scope, &result) == FVM_OK);
    Api.value_number(args, 40);
    CHECK(Api.object_set_bytes(context, capture, "bias", 4, args) == FVM_OK);
    CHECK(Api.register_function_rooted_bytes(other, "foreign", 7, add_native, capture, capture) == FVM_INVALID_ARGUMENT);
    CHECK(Api.register_function_rooted_bytes(context, "addNative", 9, add_native, capture, capture) == FVM_OK);
    CHECK(Api.gc_roots_end(scope) == FVM_OK);
    CHECK(Api.stack_register_cfunction_bytes(context, "addStack", 8, add_stack, 0) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    Api.value_number(args, 2);
    CHECK(Api.call_bytes(context, "addNative", 9, 1, args, &result) == FVM_OK &&
        result.type == FVM_VALUE_NUMBER && result.number == 42);
    Api.value_number(args, 20);
    Api.value_number(args + 1, 22);
    CHECK(Api.call_bytes(context, "addStack", 8, 2, args, &result) == FVM_OK &&
        result.type == FVM_VALUE_NUMBER && result.number == 42);
    return 1;
}


/* EN: Execute source-described AVM1 CallFunction for both callback shapes
 * and require real native entry counters in JIT mode (no fallback).
 * RU: Исполнить AVM1 CallFunction для двух форм callback и потребовать
 * фактические счётчики входа в машинный код в JIT (без fallback). */
static int exercise(FVM_Context *context, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0x96, 3, 0, 0, 'a', 0, /* Push result name / Имя результата. */
        0x96, 5, 0, 7, 2, 0, 0, 0, /* Argument 2 / Аргумент 2. */
        0x96, 5, 0, 7, 1, 0, 0, 0, /* Argument count 1 / Число аргументов. */
        0x96, 11, 0, 0, 'a','d','d','N','a','t','i','v','e',0,
        0x3d, 0x1d, /* CallFunction and SetVariable / Вызвать и записать. */
        0x96, 3, 0, 0, 'b', 0,
        0x96, 5, 0, 7, 22, 0, 0, 0,
        0x96, 5, 0, 7, 20, 0, 0, 0,
        0x96, 5, 0, 7, 2, 0, 0, 0,
        0x96, 10, 0, 0, 'a','d','d','S','t','a','c','k',0,
        0x3d, 0x1d, 0
    };
    FVM_ExecutionStats before;
    FVM_ExecutionStats after;
    FVM_Value result;
    unsigned native_before = NativeCalls;
    unsigned stack_before = StackCalls;
    Api.value_number(&result, -1);
    CHECK(Api.set_global_bytes(context, "a", 1, &result) == FVM_OK);
    CHECK(Api.set_global_bytes(context, "b", 1, &result) == FVM_OK);
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    CHECK(fvm_execution_get_stats(context, &before) == FVM_OK);
    CHECK(fvm_avm1_execute(context, code, sizeof(code)) == FVM_OK);
    CHECK(Api.get_global_bytes(context, "a", 1, &result) == FVM_OK &&
        result.type == FVM_VALUE_NUMBER && result.number == 42);
    CHECK(Api.get_global_bytes(context, "b", 1, &result) == FVM_OK &&
        result.type == FVM_VALUE_NUMBER && result.number == 42);
    CHECK(NativeCalls == native_before + 1U && StackCalls == stack_before + 1U);
    CHECK(fvm_execution_get_stats(context, &after) == FVM_OK);
    if (mode == FVM_EXECUTION_JIT)
    {
        CHECK(after.native_entries > before.native_entries &&
            after.fallbacks == before.fallbacks &&
            after.interpreter_entries == before.interpreter_entries);
    }
    else
    {
        CHECK(after.interpreter_entries > before.interpreter_entries &&
            after.native_entries == before.native_entries);
    }
    printf("NativeApi engine %d: PASS native=%lu fallback=%lu\n", (int)mode,
        after.native_entries - before.native_entries, after.fallbacks - before.fallbacks);
    return 1;
}


/* EN: Create independent contexts; exercise both registered callback forms.
 * RU: Создать независимые контексты; проверить обе формы регистрации. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Context *other = 0;
    int ok;
    if (!negotiate() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK ||
        fvm_context_create(runtime, &other) != FVM_OK)
    {
        return 1;
    }
    ok = install(context, other) && exercise(context, FVM_EXECUTION_INTERPRETER);
    if (ok && fvm_jit_available())
    {
        ok = exercise(context, FVM_EXECUTION_JIT);
    }
    else if (ok)
    {
        puts("NativeApi JIT unavailable in this build");
    }
    fvm_context_destroy(other);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return ok ? 0 : 1;
}
