/* Copyright (c) 2027 bhgv
 * [GC:] EN: Run the AIR ExtensionContext factory through actual AVM2 methods.
 * RU: Проверить фабрику AIR ExtensionContext через настоящие методы AVM2.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/fre_status.hpp"
#include "../src/avm2/host_bindings.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/core/object_root_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"AIR FRE %d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using namespace avm2_test;

enum Key
{
    Class = 1, Create, Dispose, Call, Data, MethodName, Status, Add, Code, Target, Print, Load,
    InfoClass, QueryInfo, Loaded, DynamicInfo, AppDescriptor, Identity, VersionText, NameText, Description, Copyright, StartInfo, Own, FirstSlot
};
enum Slot
{
    Factory = 1, IsContext, Use, Release, Save, Extract, Bound, Watch, Note, Retire, Fail, Activate, Named, Indirect,
    Inspect, Typed, GetLoaded, GetDynamicInfo, GetAppDescriptor, GetIdentity, GetVersionText, GetNameText,
    GetDescription, GetCopyright, LoadInfo, BoundLoad, Overwrite, HasFlag, InFlag,
    Bridge, Payload, Compute, ThrowValue, StoreValue, ThrowError, MakeRecord, End
};
const unsigned char arity[] = {0, 2, 1, 1, 1, 2, 1, 1, 2, 1, 1, 1, 2, 2, 2,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 1, 1, 1, 1, 0}; /* Arguments / Аргументы. */
unsigned int starts; /* Native initializations / Инициализации. */
unsigned int stops;  /* Finalizers / Финализаторы. */
FREContext token;    /* Last live identity / Последний токен. */


#include "fre_air_record.inc"


/* EN: Assemble typed tests using flash.external and the public member
 * namespace. Each slot contains an independently invocable closure.
 * RU: Собрать проверки с flash.external и публичными именами.
 * Каждый слот содержит отдельно вызываемое замыкание. */
Bytes film(unsigned char version, bool force_info = false)
{
    const char *names[] = {"ExtensionContext", "createExtensionContext", "dispose", "call",
        "actionScriptData", "read", "status", "addEventListener", "code", "target", "trace", "loadExtension",
        version >= 50 || force_info ? "ExtensionInfo" : "ExtensionContext", "getExtensionInfo", "isLoaded", "isDynamic", "inAppDescriptor", "extensionID",
        "versionNumber", "name", "description", "copyright", "load", "hasOwnProperty",
        "factory", "isContext", "use", "release", "save",
        "extract", "bound", "watch", "note", "retire", "fail", "activate", "named", "indirect",
        "testInspect", "testTyped", "testGetLoaded", "testGetDynamicInfo", "testGetAppDescriptor",
        "testGetIdentity", "testGetVersionText", "testGetNameText", "testGetDescription", "testGetCopyright",
        "testLoadInfo", "testBoundLoad", "testOverwrite", "testHasFlag", "testInFlag",
        "bridge", "payload", "compute", "throwValue", "storeValue", "throwError", "makeRecord",
        "Object", "GuestRecord", "value", "int", "reject", "flash.external"};
    const unsigned char package = sizeof(names) / sizeof(*names);
    const unsigned char header[] = {16,0,46,0,0,0,0,package+1};
    Bytes abc(header, header + sizeof(header));
    for (unsigned char i = 0; i < package; ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char ns[] = {3,0x16,0,0x16,package,0,package};
    abc.insert(abc.end(), ns, ns + sizeof(ns));
    for (unsigned char i = 1; i < package; ++i)
    {
        const unsigned char key[] = {7, static_cast<unsigned char>(i == Class || i == InfoClass ? 2 : 1), i};
        abc.insert(abc.end(), key, key + sizeof(key));
    }
    abc.push_back(TotalMethods);
    for (unsigned char i = 0; i < End; ++i)
    {
        abc.push_back(arity[i]);
        abc.insert(abc.end(), arity[i] + 3, 0);
    }
    record_traits(abc);
    const unsigned char begin[] = {0xd0,0x30,0xd0,0x60,Base,0x2a,0x30,0x58,0,0x1d,0x68,Record};
    Bytes init(begin, begin + sizeof(begin));
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(FirstSlot+i-1),0,i,0,0};
        abc.insert(abc.end(), trait, trait + sizeof(trait));
        const unsigned char closure[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(), closure, closure + sizeof(closure));
    }
    const unsigned char publish[] = {Record,4,End,0};
    abc.insert(abc.end(),publish,publish+sizeof(publish));
    init.push_back(0x47);
    abc.push_back(TotalMethods);
    body(abc, 0, 3, 1, 0, 2, &init[0], init.size());
    const unsigned char make[] = {0x60,Class,0xd1,0xd2,0x46,Create,2,0x48};
    const unsigned char is[] = {0xd1,0xb2,Class,0x48};
    const unsigned char use[] = {0xd1,0x2c,MethodName,0x46,Call,1,0x48};
    const unsigned char release[] = {0xd1,0x4f,Dispose,0,0x47};
    const unsigned char save[] = {0xd1,0xd2,0x61,Data,0x47};
    const unsigned char extract[] = {0xd1,0x66,Call,0x48};
    const unsigned char bound[] = {0xd1,0x66,Dispose,0x20,0x41,0,0x47};
    const unsigned char watch[] = {0xd1,0x2c,Status,0xd2,0x4f,Add,2,0x47};
    const unsigned char note[] = {0x5d,Print,0xd1,0x66,Code,0x4f,Print,1,0x47};
    const unsigned char retire[] = {0x5d,Print,0xd1,0x66,Code,0x4f,Print,1,
        0xd1,0x66,Target,0x4f,Dispose,0,0x47};
    const unsigned char fail[] = {0xd1,0x66,Code,0x03};
    const unsigned char activate[] = {0x60,Class,0xd1,0xd2,0x46,Load,2,0x48};
    const unsigned char named[] = {0xd1,0xd2,0x46,Call,1,0x48};
    const unsigned char indirect[] = {0xd1,0x20,0xd2,0x41,1,0x48};
    const unsigned char opInspect[] = {0x60,Class,0xd1,0x46,QueryInfo,1,0x48};
    const unsigned char opTyped[] = {0xd1,0xb2,InfoClass,0x48};
    const unsigned char opGetLoaded[] = {0xd1,0x66,Loaded,0x48};
    const unsigned char opGetDynamicInfo[] = {0xd1,0x66,DynamicInfo,0x48};
    const unsigned char opGetAppDescriptor[] = {0xd1,0x66,AppDescriptor,0x48};
    const unsigned char opGetIdentity[] = {0xd1,0x66,Identity,0x48};
    const unsigned char opGetVersionText[] = {0xd1,0x66,VersionText,0x48};
    const unsigned char opGetNameText[] = {0xd1,0x66,NameText,0x48};
    const unsigned char opGetDescription[] = {0xd1,0x66,Description,0x48};
    const unsigned char opGetCopyright[] = {0xd1,0x66,Copyright,0x48};
    const unsigned char opLoadInfo[] = {0xd1,0x46,StartInfo,0,0x48};
    const unsigned char opBoundLoad[] = {0xd1,0x66,StartInfo,0x20,0x41,0,0x48};
    const unsigned char opOverwrite[] = {0xd1,0x26,0x61,Loaded,0x47};
    const unsigned char opHasFlag[] = {0xd1,0x2c,Loaded,0x46,Own,1,0x48};
    const unsigned char opInFlag[] = {0x2c,Loaded,0xd1,0xb4,0x48};
    const unsigned char bridge[] = {0xd1,0x2c,FirstSlot+Bridge-1,0xd2,0x46,Call,2,0x48};
    const unsigned char payload[] = {0x2c,MethodName,0xd1,0x2c,Code,0xd2,0x55,2,0x48};
    const unsigned char compute[] = {0xd0,0x66,Code,0xd1,0xa0,0x48};
    const unsigned char throwValue[] = {0xd1,0x03};
    const unsigned char storeValue[] = {0xd0,0xd1,0x61,Code,0x47};
    const unsigned char throwError[] = {0x20,0x66,Code,0x48};
    const unsigned char makeRecord[] = {0x60,Record,0x24,7,0x42,1,0x48};
    const unsigned char *code[] = {make,is,use,release,save,extract,bound,watch,note,retire,fail,activate,named,indirect,
        opInspect,opTyped,opGetLoaded,opGetDynamicInfo,opGetAppDescriptor,
        opGetIdentity,opGetVersionText,opGetNameText,opGetDescription,opGetCopyright,
        opLoadInfo,opBoundLoad,opOverwrite,opHasFlag,opInFlag,bridge,payload,compute,throwValue,storeValue,throwError,makeRecord};
    const size_t sizes[] = {sizeof(make),sizeof(is),sizeof(use),sizeof(release),
        sizeof(save),sizeof(extract),sizeof(bound),sizeof(watch),sizeof(note),sizeof(retire),sizeof(fail),
        sizeof(activate),sizeof(named),sizeof(indirect),
        sizeof(opInspect),sizeof(opTyped),sizeof(opGetLoaded),sizeof(opGetDynamicInfo),
        sizeof(opGetAppDescriptor),sizeof(opGetIdentity),sizeof(opGetVersionText),sizeof(opGetNameText),
        sizeof(opGetDescription),sizeof(opGetCopyright),sizeof(opLoadInfo),sizeof(opBoundLoad),
        sizeof(opOverwrite),sizeof(opHasFlag),sizeof(opInFlag),
        sizeof(bridge),sizeof(payload),sizeof(compute),sizeof(throwValue),sizeof(storeValue),sizeof(throwError),sizeof(makeRecord)};
    for (unsigned char i = 1; i < End; ++i)
    {
        body(abc, i, 4, arity[i]+1, 1, 1, code[i-1], sizes[i-1]);
    }
    record_bodies(abc);
    return movie(abc, 0, false, version);
}


#include "fre_air_guest.inc"


/* EN: Fetch the script value in the bound callback, without arguments.
 * RU: Получить значение AS3 в связанном обработчике без аргументов. */
FREObject read_slot(FREContext context, void *, uint32_t argc, FREObject *)
{
    FREObject value = 0;
    return !argc && FREGetContextActionScriptData(context, &value) == FRE_OK ? value : 0;
}


/* EN: Return a foreign token without dereferencing it.
 * RU: Вернуть посторонний токен без разыменования. */
FREObject invalid_result(FREContext, void *, uint32_t, FREObject *)
{
    return reinterpret_cast<FREObject>(&starts);
}


/* EN: Accept an absent, empty or known type. Return an invalid table on
 * purpose for other types to exercise initialization rollback.
 * RU: Принять отсутствующий, пустой или известный тип. Для остальных типов
 * вернуть ошибочную таблицу для проверки отката. */
void start(void *, const uint8_t *type, FREContext context, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entries[] = {
        {reinterpret_cast<const uint8_t *>("read"), 0, read_slot},
        {reinterpret_cast<const uint8_t *>("invalid"), 0, invalid_result},
        {reinterpret_cast<const uint8_t *>("bridge"), 0, guest_bridge}
    };
    ++starts;
    token = context;
    *count = 3;
    *table = !type || !*type || !std::strcmp(reinterpret_cast<const char *>(type), "demo") ? entries : 0;
}


/* EN: Count actual callbacks, including on owner detach.
 * RU: Подсчитать реальные завершения, в том числе после удаления VM. */
void finish(FREContext)
{
    ++stops;
}


/* EN: Install the test initializer and finalizer with no extra host data.
 * RU: Установить тестовые обработчики без дополнительных данных хоста. */
void open_extension(void **data, FREContextInitializer *init, FREContextFinalizer *end)
{
    *data = 0;
    *init = start;
    *end = finish;
}


/* [GC:] EN: Run a closure of root with borrowed args, return the VM result.
 * RU: Выполнить замыкание root с заимствованными args, вернуть результат VM. */
FVM_Result run(FVM_Object *root, Slot slot, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End+1)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(root->owner);
    return fvm_avm2::invoke_function(root->owner, plan->entries[0].state.values[slot].object,
        receiver, arity[slot], args, 1024*1024, 0, work, out);
}


/* EN: Require an exact error class, then clear it for the next call.
 * RU: Проверить точный класс исключения и снять его до следующего вызова. */
bool fault(FVM_Context *owner, FVM_Result status, fvm_avm2::GlobalNative expected)
{
    FVM_Value error;
    CHECK(status == FVM_EXCEPTION && fvm_exception_get(owner, &error) == FVM_OK);
    CHECK(error.type == FVM_VALUE_OBJECT && fvm_avm2::error_value_id(*error.object) == expected);
    return fvm_exception_clear(owner) == FVM_OK;
}


/* [GC:] EN: Create one scripted subscriber on root, retain only the native
 * posting token. listener selects the closure to invoke on notification.
 * RU: Создать подписчика AS3 на root и сохранить только токен отправителя.
 * listener выбирает замыкание для обработки уведомления. */
bool subscribe(FVM_Object *root, const char *identity, Slot listener, FREContext &address)
{
    FVM_Value args[2], values[2], unused;
    CHECK(fvm_value_string(args, identity) == FVM_OK && fvm_value_string(args+1, "demo") == FVM_OK);
    CHECK(run(root, Factory, args, values[0]) == FVM_OK && values[0].type == FVM_VALUE_OBJECT);
    address = token;
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    values[1] = plan->entries[0].state.values[listener];
    CHECK(run(root, Watch, values, unused) == FVM_OK);
    return true;
}


/* EN: Post one short code to the supplied token, reporting queue admission.
 * RU: Отправить короткий код по токену и вернуть результат постановки в очередь. */
bool post(FREContext address, const char *code)
{
    return FREDispatchStatusEventAsync(address, reinterpret_cast<const uint8_t *>(code),
        reinterpret_cast<const uint8_t *>("info")) == FRE_OK;
}


/* EN: Count a host-native notification without entering the VM.
 * RU: Считать сигнал хоста без входа в VM. */
void event_wake(void *state)
{
    ++*static_cast<unsigned int *>(state);
}


/* [GC:] EN: Check pause, zero-time polling, reentry protection, fair order,
 * self-disposal and exceptions. No listener can replay a popped message.
 * RU: Проверить паузу, нулевой шаг, запрет повторного входа, чередование,
 * самоотзыв и исключение. Слушатель не повторяет извлечённое сообщение. */
bool events(FVM_Context *owner, Trace &trace)
{
    FVM_FREExtension *left = 0;
    FVM_FREExtension *right = 0;
    CHECK(fvm_fre_extension_open(owner, open_extension, 0, &left) == FVM_OK);
    CHECK(fvm_fre_extension_open(owner, open_extension, 0, &right) == FVM_OK);
    CHECK(fvm_fre_extension_publish(left, "left", 2) == FVM_OK);
    CHECK(fvm_fre_extension_publish(right, "right", 1) == FVM_OK);
    unsigned int left_wakes = 0, right_wakes = 0;
    CHECK(fvm_fre_extension_status_notify(left, event_wake, &left_wakes) == FVM_OK);
    CHECK(fvm_fre_extension_status_notify(right, event_wake, &right_wakes) == FVM_OK);
    FREContext a, b, c;
    CHECK(subscribe(trace.root, "left", Retire, a));
    CHECK(subscribe(trace.root, "left", Note, b));
    CHECK(subscribe(trace.root, "right", Note, c));
    CHECK(post(a, "A") && post(a, "discard") && post(b, "B") && post(b, "D"));
    CHECK(post(c, "C") && post(c, "E"));
    CHECK(left_wakes == 4 && right_wakes == 2);
    size_t left_pending = 0, right_pending = 0;
    CHECK(fvm_fre_extension_status_pending(left, &left_pending) == FVM_OK && left_pending == 4);
    CHECK(fvm_fre_extension_status_pending(right, &right_pending) == FVM_OK && right_pending == 2);
    owner->player9_system_paused = true;
    CHECK(fvm_advance(owner, 0) == FVM_OK && trace.lines.empty());
    owner->player9_system_paused = false;
    const char *expected[] = {"C","B","E","A","D"};
    const size_t left_counts[] = {4, 3, 3, 1, 0};
    const size_t right_counts[] = {1, 1, 0, 0, 0};
    for (unsigned int i = 0; i < 5; ++i)
    {
        CHECK(fvm_gc_collect(owner, 0) == FVM_OK);
        CHECK(fvm_advance(owner, i == 2 ? 100 : 0) == FVM_OK);
        CHECK(trace.lines.size() == i+1 && trace.lines[i] == expected[i]);
        CHECK(fvm_fre_extension_status_pending(left, &left_pending) == FVM_OK && left_pending == left_counts[i]);
        CHECK(fvm_fre_extension_status_pending(right, &right_pending) == FVM_OK && right_pending == right_counts[i]);
    }
    CHECK(!post(a, "stale") && fvm_advance(owner, 0) == FVM_OK && trace.lines.size() == 5);
    CHECK(subscribe(trace.root, "left", Fail, a) && post(a, "first") && post(a, "second"));
    const char *messages[] = {"first","second"};
    for (unsigned int i = 0; i < 2; ++i)
    {
        CHECK(fvm_advance(owner, 0) == FVM_EXCEPTION);
        FVM_Value error;
        CHECK(fvm_exception_get(owner, &error) == FVM_OK && error.type == FVM_VALUE_STRING);
        CHECK(!std::strcmp(error.string, messages[i]));
        CHECK(fvm_exception_clear(owner) == FVM_OK);
    }
    CHECK(fvm_advance(owner, 0) == FVM_OK);
    CHECK(fvm_fre_extension_close(left) == FVM_OK && fvm_fre_extension_close(right) == FVM_OK);
    return true;
}


#include "fre_air_delayed.inc"


/* [GC:] EN: Exercise duplicate IDs, failed startup, per-owner isolation,
 * revocation, quota reuse and finalization on explicit or detached close.
 * RU: Проверить совпадение имён, откат, изоляцию VM, отзыв, повторное
 * выделение и завершение до либо после удаления владельца. */
bool exercise(FVM_Runtime *runtime, FVM_ExecutionMode mode, unsigned char version, FVM_AIRProfile profile)
{
    starts = 0;
    stops = 0;
    FVM_Context *owner = 0;
    FVM_Context *other = 0;
    FVM_FREExtension *extension = 0;
    FVM_FREExtension *second = 0;
    FVM_FREContext *manual = 0;
    CHECK(fvm_context_create(runtime, &owner) == FVM_OK && fvm_context_create(runtime, &other) == FVM_OK);
    CHECK(fvm_execution_set_mode(owner, mode, 0) == FVM_OK);
    CHECK(fvm_gc_string_mode(owner, FVM_GC_STRINGS_TRACED) == FVM_OK);
    CHECK(fvm_fre_extension_open(owner, open_extension, 0, &extension) == FVM_OK);
    CHECK(fvm_fre_extension_open(owner, open_extension, 0, &second) == FVM_OK);
    char id[] = "org.demo";
    CHECK(fvm_fre_extension_publish(extension, id, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_extension_publish(extension, "x..y", 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_extension_publish(extension, id, 1) == FVM_OK);
    CHECK(fvm_fre_extension_publish(second, id, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_fre_extension_publish(extension, "other", 2) == FVM_INVALID_ARGUMENT);
    FVM_Value args[2], value, target[2];
    CHECK(fvm_value_string(args, "org.demo") == FVM_OK && fvm_value_string(args+1, "demo") == FVM_OK);
    id[0] = 'x';
    CHECK(fvm_fre_air_create(other, args, value) == FVM_OK && value.type == FVM_VALUE_NULL);
    const Bytes player = film(43);
    Trace denied;
    const FVM_Result admission = first_frame(player, denied, other);
    if (admission == FVM_OK)
    {
        CHECK(run(denied.root, Factory, args, value) != FVM_OK);
    }
    else
    {
        CHECK(admission == FVM_UNSUPPORTED || admission == FVM_EXCEPTION);
    }
    CHECK(!starts);
    fvm_context_destroy(other);
    if (version == 44)
    {
        FVM_Context *older = 0;
        CHECK(fvm_context_create(runtime, &older) == FVM_OK);
        CHECK(fvm_execution_set_mode(older, mode, 0) == FVM_OK);
        const Bytes newer = film(version, true);
        Trace rejected;
        CHECK(first_frame(newer, rejected, older, &profile) == FVM_UNSUPPORTED);
        fvm_context_destroy(older);
    }
    const Bytes image = film(version);
    Trace trace;
    const FVM_Result loaded = first_frame(image, trace, owner, &profile);
    CHECK(loaded == FVM_OK);
    FVM_Object *root = trace.root;
    CHECK(fvm_value_string_bytes(args, "org.demo\0x", 10) == FVM_OK);
    CHECK(run(root, Factory, args, value) == FVM_EXCEPTION && !starts);
    CHECK(fvm_exception_clear(owner) == FVM_OK);
    CHECK(fvm_value_string(args, "unknown") == FVM_OK);
    CHECK(run(root, Factory, args, value) == FVM_OK && value.type == FVM_VALUE_NULL && !starts);
    CHECK(fvm_value_string(args, "org.demo") == FVM_OK && fvm_value_string(args+1, "bad") == FVM_OK);
    CHECK(run(root, Factory, args, value) == FVM_OK && value.type == FVM_VALUE_NULL && starts == 1 && stops == 1);
    CHECK(fvm_value_string(args+1, "demo") == FVM_OK);
    CHECK(run(root, Factory, args, target[0]) == FVM_OK && target[0].type == FVM_VALUE_OBJECT);
    {
        FVM_ObjectRootScope keep(owner, target[0].object);
        CHECK(run(root, IsContext, target, value) == FVM_OK && value.type == FVM_VALUE_BOOLEAN && value.boolean);
        CHECK(run(root, Factory, args, value) == FVM_OK && value.type == FVM_VALUE_NULL && starts == 2);
        fvm_value_number(target + 1, 42);
        CHECK(run(root, Save, target, value) == FVM_OK);
        CHECK(fvm_gc_collect(owner, 0) == FVM_OK);
        CHECK(run(root, Use, target, value) == FVM_OK && value.type == FVM_VALUE_NUMBER && value.number == 42);
        FVM_Value key, saved;
        CHECK(fvm_value_string(&key, "read") == FVM_OK);
        CHECK(run(root, Extract, target, saved) == FVM_OK && saved.type == FVM_VALUE_OBJECT);
        FVM_ObjectRootScope pin(owner, saved.object);
        CHECK(guest_calls(root,target[0],saved.object));
        FVM_Value call[2];
        call[0] = saved;
        CHECK(fvm_value_string(call + 1, "read") == FVM_OK);
        CHECK(run(root, Indirect, call, value) == FVM_OK && value.number == 42);
        CHECK(fvm_value_string(call + 1, "missing") == FVM_OK);
        target[1] = call[1];
        CHECK(fault(owner, run(root, Named, target, value), fvm_avm2::NativeArgumentError));
        CHECK(fault(owner, run(root, Indirect, call, value), fvm_avm2::NativeArgumentError));
        CHECK(fvm_function_invoke(owner, saved.object, 0, 1, call + 1, &value) == FVM_NOT_FOUND);
        CHECK(fvm_value_string_bytes(call + 1, "read\0x", 6) == FVM_OK);
        CHECK(fault(owner, run(root, Indirect, call, value), fvm_avm2::NativeArgumentError));
        CHECK(fvm_value_string(call + 1, "invalid") == FVM_OK);
        CHECK(fault(owner, run(root, Indirect, call, value), fvm_avm2::NativeError));
        CHECK(fvm_function_invoke(owner, saved.object, 0, 1, call + 1, &value) == FVM_INVALID_ARGUMENT);
        CHECK(fvm_value_string(call + 1, "read") == FVM_OK);
        const FREContext withdrawn = token;
        CHECK(run(root, Release, target, value) == FVM_OK && stops == 2);
        CHECK(run(root, Release, target, value) == FVM_OK && stops == 2);
        CHECK(fvm_gc_collect(owner, 0) == FVM_OK);
        CHECK(fault(owner, run(root, Use, target, value), fvm_avm2::NativeError));
        CHECK(fault(owner, run(root, Indirect, call, value), fvm_avm2::NativeError));
        CHECK(fvm_function_invoke(owner, saved.object, 0, 1, &key, &value) == FVM_NOT_FOUND);
        const uint8_t text[] = "late";
        CHECK(FREDispatchStatusEventAsync(withdrawn, text, text) == FRE_INVALID_ARGUMENT);
    }
    fvm_value_undefined(args + 1);
    args[1].type = FVM_VALUE_NULL;
    CHECK(run(root, Factory, args, target[0]) == FVM_OK && target[0].type == FVM_VALUE_OBJECT);
    CHECK(run(root, Bound, target, value) == FVM_OK && stops == 3);
    CHECK(fvm_value_string(args+1, "") == FVM_OK);
    CHECK(run(root, Factory, args, target[0]) == FVM_OK && starts == 4);
    CHECK(fvm_fre_context_create(extension, 0, &manual) == FVM_OK);
    CHECK(fvm_fre_extension_close(extension) == FVM_INVALID_ARGUMENT && stops == 3);
    CHECK(fvm_fre_context_dispose(manual) == FVM_OK && stops == 4);
    CHECK(events(owner, trace) && starts == 9 && stops == 8);
    CHECK(delayed(owner, root, version));
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(owner, &stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
    if (version == 51)
    {
        fvm_context_destroy(owner);
        owner = 0;
        CHECK(stops == starts-1);
    }
    CHECK(fvm_fre_extension_close(extension) == FVM_OK && starts == stops);
    if (owner)
    {
        CHECK(fvm_fre_extension_publish(second, "org.demo", 1) == FVM_OK);
        fvm_context_destroy(owner);
    }
    CHECK(fvm_fre_extension_close(second) == FVM_OK);
    return true;
}
}


/* EN: Require each admitted AIR profile in both supported execution modes.
 * RU: Проверить каждый допущенный профиль AIR в обоих доступных режимах. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const unsigned char versions[] = {44,50,51};
    const FVM_AIRProfile profiles[] = {FVM_AIR_33_1,FVM_AIR_50,FVM_AIR_51};
    for (unsigned int i = 0; i < 6; ++i)
    {
        const FVM_ExecutionMode mode = i%2 ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
        if (mode == FVM_EXECUTION_JIT && !fvm_jit_available())
        {
            continue;
        }
        if (!exercise(runtime, mode, versions[i/2], profiles[i/2]))
        {
            return 1;
        }
        std::printf("PASS AIR ExtensionContext SWF%u mode=%d\n", versions[i/2], mode);
    }
    fvm_runtime_destroy(runtime);
    return 0;
}
