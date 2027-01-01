/* Copyright (c) 2026 bhgv
 * [GC:] EN: Drive trusted FRE callbacks from source-built Player and AIR ABC.
 * RU: Вызов доверенных обработчиков FRE из собранного в памяти ABC Player и AIR.
 */
#include "native_module/guest.hpp"
#include "../ports/thread_port.h"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/air.h"
#include "flashvm/capability.h"
#include "flashvm/transfer.h"
#include "flashvm/execution_mode.h"
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "../src/avm2/fre_status.hpp"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FRE:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;


#include "fre_remote.inc"


/* EN: One synchronous test case with independent per-context state.
 * RU: Один синхронный сценарий с независимыми данными контекстов. */
struct State
{
    FVM_Context *owner;            /* Test VM / Тестовая VM. */
    FVM_FREExtension *extension;   /* Shared extension / Общее расширение. */
    FVM_FREContext *first;         /* Handle under test / Первый экземпляр. */
    FREContext tokens[2];          /* Distinct identities / Разные контексты. */
    FREObject saved;               /* Deliberately stale / Устаревший токен. */
    unsigned int offsets[2];       /* Context-specific terms / Слагаемые. */
    unsigned int initialized;      /* Context starts / Создания. */
    unsigned int finalized;        /* Context ends / Завершения. */
    unsigned int calls;            /* Callback count / Число вызовов. */
    bool valid;                    /* Callback checks / Проверки. */
    bool closed;                   /* Extension finalized / Расширение закрыто. */
};
State state;                       /* One owner at a time / Один владелец. */
uint8_t name[] = "change";         /* Mutated after copying / Изменяется после копии. */


/* EN: Confirm a second thread cannot inspect the live owner's tokens.
 * RU: Убедиться, что другой поток не видит токены владельца во время вызова. */
void foreign(void *result)
{
    void *data = 0;
    FREObjectType type;
    *static_cast<bool *>(result) = FREGetObjectType(state.saved, &type) == FRE_WRONG_THREAD &&
        FREGetContextNativeData(state.tokens[0], &data) == FRE_WRONG_THREAD &&
        FRESetContextNativeData(state.tokens[0], 0) == FRE_WRONG_THREAD;
}


/* EN: Check callback data and reentry guards, then convert the borrowed argument
 * to a new result. The second entry deliberately returns a stale token.
 * RU: Проверить данные и запрет повторного входа, преобразовать заимствованный
 * аргумент в результат. Вторая функция намеренно возвращает старый токен. */
FREObject change(FREContext ctx, void *operation, uint32_t argc, FREObject argv[])
{
    ++state.calls;
    void *data = 0;
    FREObjectType type;
    const unsigned int index = ctx == state.tokens[0] ? 0 : 1;
    if (argc != 1 || ctx != state.tokens[index] || FREGetContextNativeData(ctx, &data) != FRE_OK ||
        data != state.offsets + index || FREGetObjectType(ctx, &type) != FRE_INVALID_OBJECT ||
        FREGetContextNativeData(argv[0], &data) != FRE_INVALID_ARGUMENT ||
        FRESetContextNativeData(state.tokens[1-index], data) != FRE_INVALID_ARGUMENT ||
        FREGetObjectType(argv[0], &type) != FRE_OK ||
        fvm_fre_extension_close(state.extension) != FVM_INVALID_ARGUMENT)
    {
        state.valid = false;
        return 0;
    }
    if (operation == &state.saved)
    {
        state.valid = state.valid && FREGetObjectType(state.saved, &type) == FRE_INVALID_OBJECT;
        return state.saved;
    }
    if (operation != &state || (!index && fvm_fre_context_dispose(state.first) != FVM_INVALID_ARGUMENT))
    {
        state.valid = false;
        return 0;
    }
    fvm_context_destroy(state.owner);
    FREObject result = 0;
    if (type == FRE_TYPE_NUMBER)
    {
        uint32_t untouched = 17;
        double input = 0;
        int32_t signed_input = 0;
        uint32_t unsigned_input = 0;
        const unsigned int offset = *static_cast<unsigned int *>(data);
        state.valid = state.valid && FREGetObjectAsBool(argv[0], &untouched) == FRE_TYPE_MISMATCH &&
            untouched == 17 && FREGetObjectAsDouble(argv[0], &input) == FRE_OK && input == 2 &&
            FREGetObjectAsInt32(argv[0], &signed_input) == FRE_OK && signed_input == input &&
            FREGetObjectAsUint32(argv[0], &unsigned_input) == FRE_OK && unsigned_input == input &&
            (index ? FRENewObjectFromUint32(unsigned_input + offset, &result) :
                FRENewObjectFromInt32(signed_input + static_cast<int32_t>(offset), &result)) == FRE_OK;
        state.saved = result;
        if (state.calls == 1)
        {
            bool isolated = false;
            FVM_PortThread *thread = fvm_port_thread_start(foreign, &isolated);
            if (thread)
            {
                fvm_port_thread_join(thread);
            }
            state.valid = state.valid && isolated;
        }
    }
    else if (type == FRE_TYPE_STRING)
    {
        uint32_t length = 0;
        const uint8_t *bytes = 0;
        const uint8_t invalid[] = {0xc0, 0x80, 0};
        state.valid = state.valid && FREGetObjectAsUTF8(argv[0], &length, &bytes) == FRE_OK &&
            length == 5 && !std::memcmp(bytes, "a\0\xd0\x91", length) &&
            FRENewObjectFromUTF8(3, invalid, &result) == FRE_INVALID_ARGUMENT &&
            FRENewObjectFromUTF8(length - 1, bytes, &result) == FRE_INVALID_ARGUMENT && !result &&
            FRENewObjectFromUTF8(length, bytes, &result) == FRE_OK;
    }
    else if (type == FRE_TYPE_BOOLEAN)
    {
        uint32_t input = 0;
        state.valid = state.valid && FREGetObjectAsBool(argv[0], &input) == FRE_OK &&
            FRENewObjectFromBool(!input, &result) == FRE_OK;
    }
    else
    {
        state.valid = state.valid && type == FRE_TYPE_NULL && !argv[0];
    }
    return result;
}


/* [GC:] EN: Return the previous shared slot and replace it with argv[0].
 * RU: Вернуть прежнее содержимое общего слота и записать argv[0]. */
FREObject exchange_data(FREContext context, void *, uint32_t argc, FREObject argv[])
{
    FREObject prior = 0;
    state.valid = state.valid && argc == 1 && FREGetContextActionScriptData(context, &prior) == FRE_OK &&
        FRESetContextActionScriptData(context, argv[0]) == FRE_OK;
    return prior;
}


/* EN: Publish three borrowed entries and a distinct native pointer for each type.
 * RU: Выдать три заимствованные записи и отдельный указатель каждому типу. */
void start(void *data, const uint8_t *type, FREContext ctx, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entries[] = {
        {name, &state, change}, {reinterpret_cast<const uint8_t *>("stale"), &state.saved, change},
        {reinterpret_cast<const uint8_t *>("exchange"), 0, exchange_data}
    };
    void *initial = &state;
    const unsigned int i = state.initialized++;
    state.tokens[i] = ctx;
    state.offsets[i] = i ? 20 : 40;
    state.valid = state.valid && data == &state && (i ? type && !std::strcmp(
        reinterpret_cast<const char *>(type), "other") : !type) &&
        FREGetContextNativeData(ctx, &initial) == FRE_OK && !initial &&
        FRESetContextNativeData(ctx, state.offsets + i) == FRE_OK;
    *count = 3;
    *table = entries;
}


/* EN: Verify that native data survives revocation until the finalizer of ctx.
 * RU: Проверить сохранность данных ctx до финализатора после отзыва. */
void finish(FREContext ctx)
{
    void *data = 0;
    unsigned int index = state.finalized++;
    state.valid = state.valid && ctx == state.tokens[index] &&
        FREGetContextNativeData(ctx, &data) == FRE_OK && data == state.offsets + index &&
        FRESetContextNativeData(ctx, 0) == FRE_OK;
}


/* EN: Return shared data and context callbacks to the owner.
 * RU: Передать владельцу общие данные и обработчики контекста. */
void open_extension(void **data, FREContextInitializer *init, FREContextFinalizer *end)
{
    *data = &state;
    *init = start;
    *end = finish;
}


/* EN: Verify last-use ordering of the borrowed extension data.
 * RU: Проверить завершение работы с заимствованными данными расширения. */
void close_extension(void *data)
{
    state.valid = state.valid && data == &state && state.initialized == state.finalized && !state.closed;
    state.closed = true;
}


/* [GC:] EN: Exchange a counted string and an object through AS3 and FRE.
 * RU: Обменяться строкой явной длины и объектом между AS3 и FRE. */
bool share_data(FVM_Object *root, FVM_Object *first, FVM_Object *second)
{
    FVM_Context *owner = root->owner;
    FVM_Value args[] = {object(first),number(0),number(0)};
    FVM_Value out;
    CHECK(guest(root, ReadData, args, out) == FVM_OK && out.type == FVM_VALUE_NULL);
    const unsigned long budget = owner->runtime->config.memory_limit_bytes;
    const unsigned long exact = sizeof(FVM_Value) + 2 * sizeof("a\0b");
    FVM_Value probe;
    CHECK(fvm_value_string_bytes(&probe,"a\0b",3) == FVM_OK);
    owner->runtime->config.memory_limit_bytes = exact;
    const FVM_Result accepted = fvm_fre_proxy_script(owner,first,&probe,0);
    owner->runtime->config.memory_limit_bytes = exact - 1;
    CHECK(fvm_value_string_bytes(&probe,"bad",3) == FVM_OK);
    const FVM_Result refused = fvm_fre_proxy_script(owner,first,&probe,0);
    owner->runtime->config.memory_limit_bytes = budget;
    CHECK(accepted == FVM_OK && refused == FVM_OUT_OF_MEMORY);
    CHECK(guest(root, ReadData, args, out) == FVM_OK && out.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&out) == 3 && !std::memcmp(out.string,"a\0b",3));
    CHECK(fvm_value_string_bytes(args+1,"a\0b",3) == FVM_OK);
    CHECK(guest(root, WriteData, args, out) == FVM_OK);
    CHECK(guest(root, ReadData, args, out) == FVM_OK && out.type == FVM_VALUE_STRING);
    FVM_Value other = object(second);
    CHECK(guest(root, ReadData, &other, out) == FVM_OK && out.type == FVM_VALUE_NULL);
    FVM_Object *plain = 0;
    CHECK(fvm_object_create(owner,&plain) == FVM_OK);
    CHECK(fvm_gc_pin(owner,plain) == FVM_OK);
    args[2] = object(plain);
    CHECK(fvm_value_string(args+1,"exchange") == FVM_OK);
    CHECK(guest(root, StaticCall, args, out) == FVM_UNSUPPORTED);
    CHECK(fvm_fre_proxy_script(owner,first,args+2,0) == FVM_UNSUPPORTED);
    plain->resource_kind = FVM_RESOURCE_OBJECT;
    plain->prototype = owner->object_builtin_prototype;
    CHECK(guest(root, StaticCall, args, out) == FVM_OK && out.type == FVM_VALUE_STRING);
    CHECK(fvm_value_string_size(&out) == 3 && !std::memcmp(out.string,"a\0b",3));
    CHECK(fvm_gc_unpin(owner,plain) == FVM_OK);
    CHECK(fvm_gc_collect(owner,0) == FVM_OK);
    CHECK(fvm_value_string(args+1,"actionScriptData") == FVM_OK);
    CHECK(guest(root, LateLength, args, out) == FVM_OK && out.type == FVM_VALUE_OBJECT && out.object == plain);
    args[2] = number(17);
    CHECK(guest(root, WriteComputed, args, out) == FVM_OK);
    CHECK(guest(root, ReadData, args, out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 17);
    CHECK(fvm_value_string(args+1,"exchange") == FVM_OK);
    CHECK(fvm_value_string_bytes(args+2,"x\0y",3) == FVM_OK);
    CHECK(guest(root, StaticCall, args, out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 17);
    FVM_Value text;
    CHECK(guest(root, ReadData, args, text) == FVM_OK && text.type == FVM_VALUE_STRING);
    CHECK(fvm_object_set(owner,second,"retained",&text) == FVM_OK);
    fvm_value_undefined(args+1);
    args[1].type = FVM_VALUE_NULL;
    CHECK(guest(root, WriteData, args, out) == FVM_OK);
    CHECK(fvm_gc_collect(owner,0) == FVM_OK);
    CHECK(fvm_object_get(owner,second,"retained",&text) == FVM_OK && text.type == FVM_VALUE_STRING);
    CHECK(fvm_value_string_size(&text) == 3 && !std::memcmp(text.string,"x\0y",3));
    CHECK(guest(root, ReadData, args, out) == FVM_OK && out.type == FVM_VALUE_NULL);
    return state.valid;
}


/* [GC:] EN: Exercise the one-argument AVM2 guest for version, revoke both
 * functions together, then use an independent context on the same owner.
 * RU: Проверить AVM2-гостя версии version с одним аргументом, групповой
 * отзыв и независимость второго контекста того же владельца. */
bool run(FVM_Context *owner, unsigned char version, FVM_ExecutionMode mode)
{
    const Bytes image = film(version);
    FVM_Object *root = 0;
    CHECK((version == 51 ? fvm_air_load_memory(owner, FVM_AIR_51, &image[0], image.size()) :
        fvm_load_memory(owner, &image[0], image.size())) == FVM_OK);
    CHECK(fvm_standard_install(owner) == FVM_OK && fvm_swf_root(owner, &root) == FVM_OK);
    CHECK(fvm_movieclip_advance(owner, root, 1) == FVM_OK);
    std::memset(&state, 0, sizeof(state));
    state.valid = true;
    state.owner = owner;
    name[0] = 'c';
    FVM_FREContext *second = 0;
    CHECK(fvm_fre_extension_open(owner, open_extension, close_extension, &state.extension) == FVM_OK);
    CHECK(fvm_fre_context_create(state.extension, 0, &state.first) == FVM_OK);
    CHECK(fvm_fre_context_create(state.extension, "other", &second) == FVM_OK);
    CHECK(state.valid && state.initialized == 2 && state.tokens[0] != state.tokens[1]);
    CHECK(fvm_fre_extension_close(state.extension) == FVM_INVALID_ARGUMENT);
    name[0] = 'C';
    FVM_Object *fn = 0;
    FVM_Object *stale = 0;
    FVM_Object *other = 0;
    FVM_Object *again = 0;
    CHECK(fvm_fre_context_function(state.first, "change", 6, &fn) == FVM_OK);
    CHECK(fvm_fre_context_function(state.first, "Change", 6, &fn) == FVM_NOT_FOUND && fn);
    CHECK(fvm_fre_context_function(state.first, "change\0x", 8, &fn) == FVM_INVALID_ARGUMENT && fn);
    CHECK(fvm_fre_context_function(state.first, "stale", 5, &stale) == FVM_OK);
    CHECK(fvm_fre_context_function(second, "change", 6, &other) == FVM_OK && other != fn);
    unsigned long reclaimed = 0;
    CHECK(fvm_gc_collect(owner, &reclaimed) == FVM_OK);
    CHECK(fvm_fre_context_function(state.first, "change", 6, &again) == FVM_OK && again == fn);
    FVM_Object *dispatcher = 0;
    FVM_Object *proxy = 0;
    CHECK(fvm_fre_context_dispatcher(state.first,&dispatcher) == FVM_OK && dispatcher != fn);
    CHECK(fvm_fre_context_dispatcher(state.first,&again) == FVM_OK && again == dispatcher);
    CHECK(fvm_fre_context_dispatcher(second,&again) == FVM_OK && again != dispatcher);
    CHECK(fvm_fre_context_dispatcher(0,&again) == FVM_INVALID_ARGUMENT && again);
    CHECK(fvm_fre_context_dispatcher(second,0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_gc_collect(owner,&reclaimed) == FVM_OK);
    FVM_Object *repeat = 0;
    CHECK(fvm_fre_context_object(state.first,&proxy) == FVM_OK && fvm_gc_pin(owner,proxy) == FVM_OK);
    CHECK(fvm_fre_status_target(owner,proxy) && fvm_gc_collect(owner,&reclaimed) == FVM_OK);
    CHECK(fvm_fre_context_object(state.first,&repeat) == FVM_OK && repeat == proxy);
    CHECK(fvm_fre_context_object(second,&repeat) == FVM_OK && repeat != proxy);
    CHECK(share_data(root,proxy,repeat));
    FVM_Value named[] = {object(proxy),number(0),number(2)};
    FVM_Value rejected;
    CHECK(fvm_function_invoke(owner,dispatcher,0,0,0,&rejected) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_function_invoke(owner,dispatcher,0,2,named+1,&rejected) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_value_string_bytes(named+1,"change\0x",8) == FVM_OK);
    CHECK(fvm_function_invoke(owner,dispatcher,0,2,named+1,&rejected) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_value_string_bytes(named+1,"Change",6) == FVM_OK);
    CHECK(fvm_function_invoke(owner,dispatcher,0,2,named+1,&rejected) == FVM_NOT_FOUND);
    CHECK(fvm_value_string_bytes(named+1,"change",6) == FVM_OK && !state.calls);
    FVM_Value args[] = {object(fn), number(0), number(2)};
    fvm_value_undefined(&args[1]);
    FVM_Value out;
    CHECK(guest(root, Direct, args, out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 42);
    CHECK(state.valid && state.calls == 1);
    double unchanged = 99;
    CHECK(FREGetObjectAsDouble(state.saved, &unchanged) == FRE_WRONG_THREAD && unchanged == 99);
    CHECK(fvm_function_invoke(owner, stale, 0, 1, args + 2, &out) == FVM_INVALID_ARGUMENT && state.valid);
    CHECK(fvm_value_string_bytes(args + 2, "a\0\xd0\x91", 4) == FVM_OK);
    CHECK(guest(root, Direct, args, out) == FVM_OK && out.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&out) == 4 && !std::memcmp(out.string, "a\0\xd0\x91", 4));
    fvm_value_boolean(args + 2, 1);
    CHECK(guest(root, Direct, args, out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
    fvm_value_undefined(args + 2);
    args[2].type = FVM_VALUE_NULL;
    CHECK(guest(root, Direct, args, out) == FVM_OK && out.type == FVM_VALUE_NULL);
    CHECK(state.valid && state.calls == 5);
    CHECK(fvm_function_invoke(owner, fn, 0, 1, args, &out) == FVM_UNSUPPORTED);
    CHECK(fvm_function_invoke(owner, fn, 0, 1, args + 1, &out) == FVM_UNSUPPORTED);
    CHECK(fvm_value_string_bytes(args + 2, "\xed\xa0\x80", 3) == FVM_OK);
    CHECK(fvm_function_invoke(owner, fn, 0, 1, args + 2, &out) == FVM_UNSUPPORTED);
    CHECK(state.calls == 5);
    CHECK(guest(root,StaticCall,named,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 42);
    CHECK(state.calls == 6 && state.valid);
    FVM_Value late[] = {object(proxy),number(0),named[1],number(2)};
    CHECK(fvm_value_string(late+1,"call") == FVM_OK);
    CHECK(guest(root,LateCall,late,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 42);
    CHECK(fvm_gc_pin(owner, fn) == FVM_OK && fvm_gc_pin(owner, stale) == FVM_OK);
    CHECK(fvm_fre_context_dispose(state.first) == FVM_OK && state.finalized == 1);
    CHECK(fvm_gc_collect(owner, &reclaimed) == FVM_OK);
    args[2] = number(2);
    CHECK(guest(root, Direct, args, out) == FVM_NOT_FOUND);
    CHECK(fvm_function_invoke(owner, stale, 0, 1, args + 2, &out) == FVM_NOT_FOUND && state.calls == 7);
    CHECK(guest(root,StaticCall,named,out) == FVM_NOT_FOUND && state.calls == 7);
    CHECK(guest(root, ReadData, named, out) == FVM_INVALID_ARGUMENT);
    CHECK(guest(root, WriteData, named, out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_gc_unpin(owner,proxy) == FVM_OK);
    CHECK(fvm_gc_unpin(owner, fn) == FVM_OK && fvm_gc_unpin(owner, stale) == FVM_OK);
    args[0] = object(other);
    CHECK(guest(root, Direct, args, out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 22);
    CHECK(state.calls == 8 && state.valid);
    CHECK(fvm_function_invoke(owner,again,0,2,named+1,&out) == FVM_OK && out.number == 22);
    CHECK(state.calls == 9 && state.valid);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(owner, &stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
    if (version == 51)
    {
        fvm_context_destroy(owner);
        state.owner = 0;
        CHECK(fvm_fre_context_function(second, "change", 6, &again) == FVM_INVALID_ARGUMENT);
        CHECK(fvm_fre_context_dispatcher(second,&again) == FVM_INVALID_ARGUMENT);
        CHECK(fvm_fre_context_object(second,&again) == FVM_INVALID_ARGUMENT);
        CHECK(state.finalized == 1 && !state.closed);
    }
    CHECK(fvm_fre_context_dispose(second) == FVM_OK && state.finalized == 2);
    CHECK(fvm_fre_extension_close(state.extension) == FVM_OK && state.closed && state.valid);
    return true;
}
}


/* EN: Check both destruction orders and actual execution modes in a fresh VM.
 * RU: Проверить оба порядка удаления и реальные режимы исполнения в новой VM. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool ok = true;
#ifdef OS_PORTS
    ok = remote_contexts(runtime);
#endif
    for (unsigned int i = 0; i < 4 && ok; ++i)
    {
        const FVM_ExecutionMode mode = i % 2 ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
        if (mode == FVM_EXECUTION_JIT && !fvm_jit_available())
        {
            continue;
        }
        const unsigned char version = i < 2 ? 9 : 51;
        FVM_Context *owner = 0;
        ok = fvm_context_create(runtime, &owner) == FVM_OK &&
            fvm_execution_set_mode(owner, mode, 0) == FVM_OK &&
            fvm_gc_string_mode(owner, FVM_GC_STRINGS_TRACED) == FVM_OK && run(owner, version, mode);
        if (state.owner)
        {
            fvm_context_destroy(state.owner);
            state.owner = 0;
        }
        std::printf("FRE SWF%u mode=%d callbacks=%u %s\n", version, mode, state.calls, ok ? "PASS" : "FAIL");
    }
    fvm_runtime_destroy(runtime);
    return ok ? 0 : 1;
}
