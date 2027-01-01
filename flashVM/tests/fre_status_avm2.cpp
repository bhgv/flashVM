/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver real FRE statuses to a source-built ActionScript listener.
 * RU: Доставлять события FRE слушателю ActionScript, собранному из исходника.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/fre_status.hpp"
#include "../src/avm2/host_bindings.hpp"
#include "../src/avm2/payload_events.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/air.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/fre.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FRE status %d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace avm2_test;

enum Key
{
    Dispatcher = 1, StatusClass, StatusConstant, AddListener, Code, Level, Type,
    Target, Current, Bubbles, Cancelable, FirstSlot
};
enum Slot
{
    Subject = 1, Last, IsStatus, GotCode, GotLevel, GotType, GotTarget, GotCurrent,
    DidBubble, CanCancel, Proxy, Thrower, SeenBeforeThrow, Watch, Observe, End
};


/* EN: Build a SWF of the requested version with two observers of StatusEvent.STATUS
 * (including a delegated target) and a third dispatcher whose listener records
 * the code and then throws it. Return the complete movie bytes.
 * RU: Собрать SWF заданной версии с двумя наблюдателями StatusEvent.STATUS
 * (включая делегирование) и третьим диспетчером, чей слушатель сохраняет код
 * и бросает его как исключение. Вернуть байты готового SWF. */
Bytes film(unsigned char version)
{
    const char *names[] = {"EventDispatcher", "StatusEvent", "STATUS", "addEventListener",
        "code", "level", "type", "target", "currentTarget", "bubbles", "cancelable",
        "subject", "last", "isStatus", "gotCode", "gotLevel", "gotType", "gotTarget",
        "gotCurrent", "didBubble", "canCancel", "proxy", "thrower", "seenBeforeThrow", "watch", "observe", "flash.events"};
    const unsigned char package = sizeof(names) / sizeof(*names);
    const unsigned char prefix[] = {16, 0, 46, 0, 0, 0, 0, package + 1};
    Bytes abc(prefix, prefix + sizeof(prefix));
    for (unsigned char i = 0; i < package; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char ns[] = {3, 0x16, 0, 0x16, package, 0, package};
    abc.insert(abc.end(), ns, ns + sizeof(ns));
    for (unsigned char i = 1; i < package; ++i)
    {
        const unsigned char key[] = {7, static_cast<unsigned char>(i <= StatusClass ? 2 : 1), i};
        abc.insert(abc.end(), key, key + sizeof(key));
    }
    const unsigned char script[] = {4, 0,0,0,0, 1,0,0,0,0, 1,0,0,0,0, 1,0,0,0,0, 0,0,1,0, End - 1};
    abc.insert(abc.end(), script, script + sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(FirstSlot + i - 1), 0, i, 0, 0};
        abc.insert(abc.end(), trait, trait + sizeof(trait));
    }
    abc.push_back(4);
    const unsigned char init[] = {0xd0,0x30, 0xd0,0x60,Dispatcher,0x42,0,0x6d,Subject,
        0xd0,0x60,Dispatcher,0xd0,0x6c,Subject,0x42,1,0x6d,Proxy,
        0xd0,0x60,Dispatcher,0x42,0,0x6d,Thrower,
        0xd0,0x40,3,0x6d,Watch, 0xd0,0x40,1,0x6d,Observe,
        0xd0,0x6c,Subject,0x60,StatusClass,0x66,StatusConstant,0x40,1,0x4f,AddListener,2,
        0xd0,0x6c,Proxy,0x60,StatusClass,0x66,StatusConstant,0x40,1,0x4f,AddListener,2,
        0xd0,0x6c,Thrower,0x60,StatusClass,0x66,StatusConstant,0x40,2,0x4f,AddListener,2,0x47};
    body(abc, 0, 3, 1, 0, 1, init, sizeof(init));
    const unsigned char head[] = {0x64,0xd1,0x6d,Last, 0x64,0xd1,0xb2,StatusClass,0x6d,IsStatus};
    Bytes listener(head, head + sizeof(head));
    for (unsigned char i = Code; i <= Cancelable; ++i)
    {
        const unsigned char field[] = {0x64,0xd1,0x66,i,0x6d,static_cast<unsigned char>(GotCode + i - Code)};
        listener.insert(listener.end(), field, field + sizeof(field));
    }
    listener.push_back(0x47);
    body(abc, 1, 2, 2, 1, 1, &listener[0], listener.size());
    const unsigned char throwing[] = {0x64,0xd1,0x66,Code,0x6d,SeenBeforeThrow,0x64,0x6c,SeenBeforeThrow,0x03};
    body(abc, 2, 2, 2, 1, 1, throwing, sizeof(throwing));
    const unsigned char watch[] = {0xd1,0x60,StatusClass,0x66,StatusConstant,0x64,0x6c,Observe,0x4f,AddListener,2,0x47};
    body(abc, 3, 3, 2, 1, 1, watch, sizeof(watch));
    return movie(abc, 0, false, version);
}


/* EN: Compare an AS3 string with the expected UTF-8 bytes.
 * RU: Сравнить строку AS3 с ожидаемыми байтами UTF-8. */
bool equal(const FVM_Value &value, const char *text)
{
    return value.type == FVM_VALUE_STRING && fvm_value_string_size(&value) == std::strlen(text) &&
        !std::memcmp(value.string, text, std::strlen(text));
}


/* [GC:] EN: Check both the listener's observations and the retained typed event.
 * RU: Проверить наблюдения слушателя и сохранённое типизированное событие. */
bool observed(const fvm_detail::vector<FVM_Value> &slots, const char *code, const char *level, FVM_Object *expected = 0)
{
    CHECK(slots[Last].type == FVM_VALUE_OBJECT && slots[Last].object);
    FVM_Object &event = *slots[Last].object;
    CHECK(fvm_avm2::payload_event_id(event) == fvm_avm2::NativeStatusEvent);
    CHECK(slots[IsStatus].type == FVM_VALUE_BOOLEAN && slots[IsStatus].boolean);
    CHECK(equal(slots[GotType], "status") && equal(slots[GotCode], code) && equal(slots[GotLevel], level));
    FVM_Object *target = expected ? expected : slots[Subject].object;
    CHECK(slots[GotTarget].object == target && slots[GotCurrent].object == target);
    CHECK(slots[DidBubble].type == FVM_VALUE_BOOLEAN && !slots[DidBubble].boolean);
    CHECK(slots[CanCancel].type == FVM_VALUE_BOOLEAN && !slots[CanCancel].boolean);
    FVM_Value key, value;
    CHECK(fvm_value_string(&key, "code") == FVM_OK);
    CHECK(fvm_avm2::read_payload_event(event, key, value) == FVM_OK && equal(value, code));
    CHECK(fvm_value_string(&key, "level") == FVM_OK);
    CHECK(fvm_avm2::read_payload_event(event, key, value) == FVM_OK && equal(value, level));
    return true;
}


FREResult enqueued = FRE_INVALID_ARGUMENT; /* Initializer result / Результат инициализатора. */


/* EN: Publish an empty table and queue a copied status on context, followed
 * by two distinct notifications for the exception case. No extension data or type.
 * RU: Вернуть пустую таблицу, поставить в очередь context копию события и
 * два разных уведомления для проверки исключения. Данные и тип не нужны. */
extern "C" void send_status(void *, const uint8_t *, FREContext context,
    uint32_t *count, const FRENamedFunction **table)
{
    uint8_t code[] = "queued";
    uint8_t level[] = "note \xf0\x9f\x94\x94";
    *table = 0;
    *count = 0;
    enqueued = FREDispatchStatusEventAsync(context, code, level);
    code[0] = level[0] = '!';
    if (enqueued == FRE_OK)
    {
        enqueued = FREDispatchStatusEventAsync(context, (const uint8_t *)"A", (const uint8_t *)"error");
    }
    if (enqueued == FRE_OK)
    {
        enqueued = FREDispatchStatusEventAsync(context, (const uint8_t *)"B", (const uint8_t *)"info");
    }
    if (enqueued == FRE_OK)
    {
        enqueued = FREDispatchStatusEventAsync(context, (const uint8_t *)"bound", (const uint8_t *)"ready");
    }
}


/* EN: Supply the initializer for an extension with no exported functions.
 * RU: Задать инициализатор расширения без экспортируемых функций. */
extern "C" void open_extension(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    *data = 0;
    *init = send_status;
    *finish = 0;
}


/* [GC:] EN: Verify rejection before dispatch, ownership and string snapshots.
 * RU: Проверить отказ до доставки, владельца и сохранение копий строк. */
bool run(FVM_Context *owner, FVM_Context *other, unsigned char version, FVM_ExecutionMode mode)
{
    const Bytes image = film(version);
    FVM_Object *root = 0;
    CHECK((version == 51 ? fvm_air_load_memory(owner, FVM_AIR_51, &image[0], image.size()) :
        fvm_load_memory(owner, &image[0], image.size())) == FVM_OK);
    CHECK(fvm_standard_install(owner) == FVM_OK && fvm_swf_root(owner, &root) == FVM_OK);
    CHECK(fvm_movieclip_advance(owner, root, 1) == FVM_OK);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    CHECK(plan && plan->entries.size() == 1 && plan->entries[0].state.values.size() == End);
    const fvm_detail::vector<FVM_Value> &slots = plan->entries[0].state.values;
    FVM_Object *target = slots[Subject].object;
    FVM_Object *proxy = slots[Proxy].object;
    CHECK(proxy && proxy != target && fvm_fre_status_target(owner, proxy));
    FVM_Object *plain = 0;
    CHECK(fvm_object_create(owner, &plain) == FVM_OK);
    FVM_ObjectRootScope retained(owner, plain);
    CHECK(fvm_fre_status_target(owner, target) && !fvm_fre_status_target(other, target));
    CHECK(fvm_fre_deliver_status(other, target, "c", "l") == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_deliver_status(owner, plain, "c", "l") == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_deliver_status(owner, 0, "c", "l") == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_deliver_status(owner, target, 0, "l") == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_deliver_status(owner, target, "c", 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_deliver_status(owner, target, "\xed\xa0\x80", "l") == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_deliver_status(owner, target, "c", "\xc0") == FVM_INVALID_ARGUMENT);
    const size_t before = owner->strings.size();
    CHECK(fvm_fre_deliver_status(owner, root, "unobserved", "message") == FVM_OK);
    CHECK(owner->strings.size() == before);
    CHECK(slots[Last].type == FVM_VALUE_UNDEFINED);
    char code[] = "ready \xd0\x91";
    char level[] = "info";
    CHECK(fvm_fre_deliver_status(owner, target, code, level) == FVM_OK);
    code[0] = level[0] = '!';
    CHECK(fvm_gc_collect(owner, 0) == FVM_OK);
    CHECK(observed(slots, "ready \xd0\x91", "info"));
    FVM_FREExtension *extension = 0;
    FVM_FREContext *context = 0;
    CHECK(fvm_fre_extension_open(owner, open_extension, 0, &extension) == FVM_OK);
    enqueued = FRE_INVALID_ARGUMENT;
    CHECK(fvm_fre_context_create(extension, 0, &context) == FVM_OK && enqueued == FRE_OK);
    CHECK(fvm_fre_context_dispatch_status(context, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_context_dispatch_status(context, plain) == FVM_INVALID_ARGUMENT);
    CHECK(observed(slots, "ready \xd0\x91", "info"));
    CHECK(fvm_fre_context_dispatch_status(context, proxy) == FVM_OK);
    /* [GC:] EN: A reached the listener. Clearing its exception must neither
     * replay A nor discard B. Keep the listener's side effect across collection.
     * RU: Событие A дошло до слушателя. Сброс исключения не должен повторить A
     * или удалить B. Проверить запись слушателя после сборки мусора. */
    CHECK(slots[SeenBeforeThrow].type == FVM_VALUE_UNDEFINED);
    CHECK(fvm_fre_context_dispatch_status(context, slots[Thrower].object) == FVM_EXCEPTION);
    FVM_Value thrown;
    CHECK(fvm_exception_get(owner, &thrown) == FVM_OK && equal(thrown, "A"));
    CHECK(fvm_exception_clear(owner) == FVM_OK);
    CHECK(fvm_gc_collect(owner, 0) == FVM_OK && equal(slots[SeenBeforeThrow], "A"));
    FVM_FREStatus pending;
    CHECK(fvm_fre_context_poll_status(context, &pending) == FVM_OK);
    CHECK(!std::strcmp(pending.code, "B") && !std::strcmp(pending.level, "info"));
    CHECK(observed(slots, "queued", "note \xf0\x9f\x94\x94"));
    FVM_Object *bound = 0;
    CHECK(fvm_fre_context_object(context,&bound) == FVM_OK && fvm_fre_status_target(owner,bound));
    {
        FVM_Value argument, receiver, ignored;
        fvm_value_undefined(&argument);
        fvm_value_undefined(&receiver);
        argument.type = FVM_VALUE_OBJECT;
        argument.object = bound;
        FVM_ExecutionWorkScope work(owner);
        CHECK(fvm_avm2::invoke_function(owner,slots[Watch].object,receiver,1,&argument,
            1024*1024,0,work,ignored) == FVM_OK);
    }
    CHECK(fvm_gc_collect(owner,0) == FVM_OK);
    CHECK(fvm_fre_context_dispatch_status(context,bound) == FVM_OK);
    CHECK(observed(slots,"bound","ready",bound));
    CHECK(fvm_fre_context_dispatch_status(context, proxy) == FVM_NOT_FOUND);
    CHECK(fvm_fre_context_dispose(context) == FVM_OK);
    CHECK(fvm_fre_extension_close(extension) == FVM_OK);
    CHECK(fvm_gc_collect(owner, 0) == FVM_OK);
    CHECK(observed(slots,"bound","ready",bound));
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(owner, &stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
    return true;
}
}


/* EN: Exercise both backends in Player 9 and AIR 51 with traced strings.
 * RU: Проверить оба режима исполнения Player 9 и AIR 51 со сборкой строк. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    bool ok = true;
    for (unsigned int i = 0; i < 4 && ok; ++i)
    {
        const FVM_ExecutionMode mode = i % 2 ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
        if (mode == FVM_EXECUTION_JIT && !fvm_jit_available())
        {
            continue;
        }
        const unsigned char version = i < 2 ? 9 : 51;
        FVM_Context *owner = 0, *other = 0;
        ok = fvm_context_create(runtime, &owner) == FVM_OK && fvm_context_create(runtime, &other) == FVM_OK &&
            fvm_execution_set_mode(owner, mode, 0) == FVM_OK &&
            fvm_gc_string_mode(owner, FVM_GC_STRINGS_TRACED) == FVM_OK && run(owner, other, version, mode);
        if (owner)
        {
            fvm_context_destroy(owner);
        }
        if (other)
        {
            fvm_context_destroy(other);
        }
        std::printf("FRE status SWF%u mode=%d %s\n", version, mode, ok ? "PASS" : "FAIL");
    }
    fvm_runtime_destroy(runtime);
    return ok ? 0 : 1;
}
