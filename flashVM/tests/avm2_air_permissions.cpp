/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise AIR permission class and capture traits in real ABC domains.
 * RU: Проверить класс разрешений AIR и свойства захвата в настоящих доменах ABC.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/core_members.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/host_bindings.hpp"
#include "../src/avm2/script.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/core/object_root_scope.hpp"
#include "flashvm/air.h"
#include "flashvm/avm1_camera.h"
#include "flashvm/avm1_microphone.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstring>

#undef CHECK
#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "AIR permissions:%d: %s\n", __LINE__, #test); return false; } } while (0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;


/* EN: Identify independently assembled closures, including late member access.
 * RU: Номера независимых замыканий, включая поздний доступ к свойству. */
enum Method
{
    Resolve = 1, /* getDefinitionByName / Поиск определения. */
    Direct, /* Static QName / Статическое имя. */
    Read, /* Read dynamic name / Чтение по имени. */
    Write, /* Attempt assignment / Попытка записи. */
    Has, /* Fixed own trait / Собственный трейт. */
    In, /* Membership / Наличие. */
    Enumerable, /* Enumeration flag / Флаг перечисления. */
    Construct, /* Construct class / Создать экземпляр. */
    DirectEvent, /* AIR event QName / Имя события AIR. */
    MakeDefault, /* Default permission status / Состояние по умолчанию. */
    MakeEvent, /* Explicit payload / Явные данные. */
    Clone, /* Clone event / Копия события. */
    Describe, /* Format event / Строка события. */
    IsType, /* Type membership / Проверка типа. */
    Dispatch, /* Dispatch event / Доставка события. */
    ClassName, /* Qualified class identity / Полное имя класса. */
    Listen, /* Register listener / Регистрация слушателя. */
    Cancel, /* Read payload and cancel delivery / Чтение данных и отмена. */
    End /* Number of closures / Число замыканий. */
};


/* EN: Emit an ABC 46.16 SWF with independent closures. Direct indicates
 * the AIR-qualified class reference; the Player fixture uses no AIR QName.
 * RU: Выпустить SWF ABC 46.16 с независимыми замыканиями. direct включает
 * полное имя класса AIR; в фильме Player этого имени нет. */
Bytes film(unsigned char version, bool direct, bool event_only = false)
{
    const char *names[] = {"flash.utils", "flash.permissions", "getDefinitionByName",
        "PermissionStatus", "hasOwnProperty", "propertyIsEnumerable",
        "resolve", "direct", "read", "write", "has", "in", "enumerable", "construct",
        "directEvent", "makeDefault", "makeEvent", "clone", "toString", "isType", "dispatch", "className",
        "flash.events", "PermissionEvent", "dispatchEvent", "getQualifiedClassName",
        "listen", "cancel", "addEventListener", "preventDefault", "status"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,32};
    Bytes abc(prefix, prefix + sizeof(prefix));
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char ns[] = {5,0x16,0,0x16,1,0x16,2,0x16,23,2,1,1,33};
    abc.insert(abc.end(), ns, ns + sizeof(ns));
    for (unsigned char i = 1; i < 32; ++i)
    {
        const unsigned char entry[] = {7, static_cast<unsigned char>(i == 3 || i == 26 ? 2 : i == 4 && direct && !event_only ? 3 : i == 24 && direct ? 4 : 1), i};
        abc.insert(abc.end(), entry, entry + sizeof(entry));
    }
    const unsigned char late[] = {0x1b,1}; /* MultinameL: public runtime name. */
    abc.insert(abc.end(), late, late + sizeof(late));
    abc.push_back(End);
    const unsigned char argc[] = {0,1,0,2,2,2,2,2,1,0,2,3,1,1,2,2,1,3,1};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(argc[i]);
        abc.insert(abc.end(), argc[i] + 3, 0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(), script, script + sizeof(script));
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(i < Listen ? 6+i : 10+i),0,i,0,0};
        abc.insert(abc.end(), trait, trait + sizeof(trait));
        const unsigned char code[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(), code, code + sizeof(code));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char resolve[] = {0x5d,3,0xd1,0x46,3,1,0x48};
    const unsigned char direct_class[] = {0x60,4,0x48};
    const unsigned char no_direct[] = {0x20,0x48};
    const unsigned char read[] = {0xd1,0xd2,0x66,32,0x48};
    const unsigned char write[] = {0xd1,0xd2,0x20,0x61,32,0x47};
    const unsigned char has[] = {0xd1,0xd2,0x46,5,1,0x48};
    const unsigned char in[] = {0xd2,0xd1,0xb4,0x48};
    const unsigned char enumerable[] = {0xd1,0xd2,0x46,6,1,0x48};
    const unsigned char construct[] = {0xd1,0x42,0,0x48};
    body(abc,Resolve,2,2,1,1,resolve,sizeof(resolve));
    body(abc,Direct,1,1,1,1,direct && !event_only ? direct_class : no_direct, direct && !event_only ? sizeof(direct_class) : sizeof(no_direct));
    body(abc,Read,2,3,1,1,read,sizeof(read));
    body(abc,Write,3,3,1,1,write,sizeof(write));
    body(abc,Has,2,3,1,1,has,sizeof(has));
    body(abc,In,2,3,1,1,in,sizeof(in));
    body(abc,Enumerable,2,3,1,1,enumerable,sizeof(enumerable));
    body(abc,Construct,1,2,1,1,construct,sizeof(construct));
    const unsigned char direct_event[] = {0x60,24,0x48};
    const unsigned char make_default[] = {0xd1,0xd2,0x42,1,0x48};
    const unsigned char make_event[] = {0xd1,0xd2,0x26,0x26,0xd3,0x42,4,0x48};
    const unsigned char clone[] = {0xd1,0x46,18,0,0x48};
    const unsigned char describe[] = {0xd1,0x46,19,0,0x48};
    const unsigned char is_type[] = {0xd1,0xd2,0xb3,0x48};
    const unsigned char dispatch[] = {0xd1,0xd2,0x46,25,1,0x48};
    const unsigned char class_name[] = {0x5d,26,0xd1,0x46,26,1,0x48};
    body(abc,DirectEvent,1,1,1,1,direct ? direct_event : no_direct,direct ? sizeof(direct_event) : sizeof(no_direct));
    body(abc,MakeDefault,2,3,1,1,make_default,sizeof(make_default));
    body(abc,MakeEvent,5,4,1,1,make_event,sizeof(make_event));
    body(abc,Clone,1,2,1,1,clone,sizeof(clone));
    body(abc,Describe,1,2,1,1,describe,sizeof(describe));
    body(abc,IsType,2,3,1,1,is_type,sizeof(is_type));
    body(abc,Dispatch,2,3,1,1,dispatch,sizeof(dispatch));
    body(abc,ClassName,2,2,1,1,class_name,sizeof(class_name));
    const unsigned char listen[] = {0xd1,0xd2,0xd3,0x4f,29,2,0x47};
    const unsigned char cancel[] = {0xd1,0x66,31,0x29,0xd1,0x4f,30,0,0x47};
    body(abc,Listen,3,4,1,1,listen,sizeof(listen));
    body(abc,Cancel,1,2,1,1,cancel,sizeof(cancel));
    return movie(abc,0,false,version);
}


/* [GC:] EN: Run a closure in clip's own caller domain with borrowed arguments.
 * RU: Выполнить замыкание в домене clip с заимствованными аргументами. */
FVM_Result call(FVM_Object *clip, Method method, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner, plan->entries[0].state.values[method].object,
        receiver, count, args, 1024*1024, 0, work, out);
}


/* [GC:] EN: Lookup an exact qualified class name through the reflective guest API.
 * RU: Найти полное имя класса через гостевой API рефлексии. */
FVM_Result resolve(FVM_Object *clip, const char *name, FVM_Value &out)
{
    FVM_Value arg;
    fvm_value_string(&arg, name);
    return call(clip, Resolve, 1, &arg, out);
}


/* [GC:] EN: Run a late member operation using a counted key and receiver.
 * RU: Выполнить позднюю операцию с получателем и именем явной длины. */
FVM_Result member(FVM_Object *clip, Method method, const FVM_Value &receiver, const char *key, FVM_Value &out)
{
    FVM_Value args[2];
    args[0] = receiver;
    fvm_value_string(&args[1], key);
    return call(clip, method, 2, args, out);
}


/* EN: Require an exact ReferenceError and clear only the expected exception.
 * RU: Требовать точный ReferenceError и снимать только ожидаемое исключение. */
bool fault(FVM_Context *context, FVM_Result status, unsigned int id)
{
    FVM_Value error, code;
    CHECK(status == FVM_EXCEPTION && fvm_exception_get(context, &error) == FVM_OK);
    CHECK(error.type == FVM_VALUE_OBJECT && error_value_id(*error.object) == NativeReferenceError);
    CHECK(fvm_object_get(context, error.object, "errorID", &code) == FVM_OK);
    CHECK(code.type == FVM_VALUE_NUMBER && code.number == id);
    return fvm_exception_clear(context) == FVM_OK;
}


/* [GC:] EN: Check both membership probes, nonenumerability, exact read and write
 * behavior. A null expected value denotes a trait hidden from a Player caller.
 * RU: Проверить наличие, неперечисляемость, чтение и запись; expected == null
 * означает скрытый от вызывающего Player трейт. */
bool trait(FVM_Object *clip, const FVM_Value &receiver, const char *key, const char *expected)
{
    FVM_Value out;
    CHECK(member(clip, In, receiver, key, out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN &&
          bool(out.boolean) == (expected != 0));
    CHECK(member(clip, Has, receiver, key, out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN &&
          bool(out.boolean) == (expected != 0));
    CHECK(member(clip, Enumerable, receiver, key, out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
    const FVM_Result status = member(clip, Read, receiver, key, out);
    if (expected)
    {
        CHECK(status == FVM_OK && core_name(out, expected));
    }
    else
    {
        CHECK(fault(clip->owner, status, 1069));
    }
    CHECK(fault(clip->owner, member(clip, Write, receiver, key, out), expected ? 1074 : 1056));
    return true;
}


/* [GC:] EN: Verify the final native Event subclass with default and explicit
 * payload, copied identity, base type, dispatch, borrowed Player access and GC.
 * RU: Проверить конечный подкласс Event: данные по умолчанию и явные,
 * идентичность копии, базовый тип, доставку, заимствование Player и GC. */
bool permission_event(FVM_Context *context, FVM_Object *root, FVM_Object *child)
{
    FVM_Value klass, direct, out;
    CHECK(resolve(root, "flash.events::PermissionEvent", klass) == FVM_OK);
    FVM_ObjectRootScope keep_class(context, klass.object);
    CHECK(call(root, DirectEvent, 0, 0, direct) == FVM_OK && direct.object == klass.object);
    CHECK(fault(context, resolve(child, "flash.events::PermissionEvent", out), 1065));
    CHECK(trait(root, klass, "PERMISSION_STATUS", "permissionStatus") &&
          trait(child, klass, "PERMISSION_STATUS", 0));
    FVM_Value args[3], default_event, event, clone;
    args[0] = klass;
    fvm_value_string(&args[1], "permissionStatus");
    fvm_value_string(&args[2], "granted");
    CHECK(fault(context, call(child, MakeDefault, 2, args, out), 1069));
    CHECK(call(root, MakeDefault, 2, args, default_event) == FVM_OK && default_event.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope keep_default(context, default_event.object);
    CHECK(trait(root, default_event, "status", "denied"));
    CHECK(call(root, MakeEvent, 3, args, event) == FVM_OK && event.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope keep_event(context, event.object);
    CHECK(trait(root, event, "status", "granted") && trait(child, event, "status", 0));
    CHECK(call(root, ClassName, 1, &event, out) == FVM_OK && core_name(out, "flash.events::PermissionEvent"));
    CHECK(call(root, Clone, 1, &event, clone) == FVM_OK && clone.type == FVM_VALUE_OBJECT && clone.object != event.object);
    FVM_ObjectRootScope keep_clone(context, clone.object);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(trait(root, clone, "status", "granted"));
    CHECK(member(root, Read, clone, "type", out) == FVM_OK && core_name(out, "permissionStatus"));
    CHECK(member(root, Read, clone, "bubbles", out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(member(root, Read, clone, "cancelable", out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && out.boolean);
    args[0] = clone;
    args[1] = klass;
    CHECK(call(root, IsType, 2, args, out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && out.boolean);
    FVM_Value event_base;
    CHECK(resolve(root, "flash.events::Event", event_base) == FVM_OK);
    FVM_ObjectRootScope keep_base(context, event_base.object);
    args[1] = event_base;
    CHECK(call(root, IsType, 2, args, out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(call(root, Describe, 1, &clone, out) == FVM_OK && out.type == FVM_VALUE_STRING);
    CHECK(std::strstr(out.string, "PermissionEvent") && std::strstr(out.string, "status=\"granted\""));
    CHECK(call(child, Describe, 1, &clone, out) == FVM_OK && out.type == FVM_VALUE_STRING);
    CHECK(!std::strstr(out.string, "status=\"granted\""));

    FVM_Value dispatcher_class, dispatcher;
    CHECK(resolve(root, "flash.events::EventDispatcher", dispatcher_class) == FVM_OK);
    FVM_ObjectRootScope keep_dispatcher_class(context, dispatcher_class.object);
    CHECK(call(root, Construct, 1, &dispatcher_class, dispatcher) == FVM_OK && dispatcher.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope keep_dispatcher(context, dispatcher.object);
    args[0] = dispatcher;
    args[1] = event;
    CHECK(call(root, Dispatch, 2, args, out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(member(root, Read, event, "target", out) == FVM_OK && out.type == FVM_VALUE_OBJECT && out.object == dispatcher.object);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    CHECK(plan && plan->entries.size() == 1 && plan->entries[0].state.values.size() == End);
    args[0] = dispatcher;
    fvm_value_string(&args[1], "permissionStatus");
    args[2] = plan->entries[0].state.values[Cancel];
    CHECK(call(root, Listen, 3, args, out) == FVM_OK);
    args[1] = clone;
    CHECK(call(root, Dispatch, 2, args, out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
    CHECK(member(root, Read, clone, "target", out) == FVM_OK && out.type == FVM_VALUE_OBJECT && out.object == dispatcher.object);

    return true;
}


/* [GC:] EN: Exercise the AIR root, ordinary Player child and rejected static
 * reference with explicit profile, source grant/revoke and forced collection.
 * RU: Проверить корень AIR, дочерний Player и запрещённую статическую ссылку,
 * явный профиль, выдачу/отзыв источника и принудительную сборку мусора. */
bool run(FVM_Context *context, unsigned char version, FVM_AIRProfile profile)
{
    const Bytes main = film(version, true);
    const Bytes player = film(43, false);
    const Bytes rejected = film(43, true);
    const Bytes rejected_event = film(43, true, true);
    FVM_Object *root = 0, *child = 0;
    CHECK(fvm_load_memory(context, &rejected_event[0], rejected_event.size()) == FVM_UNSUPPORTED);
    CHECK(fvm_load_memory(context, &rejected[0], rejected.size()) == FVM_UNSUPPORTED);
    CHECK(fvm_air_load_memory(context, profile, &main[0], main.size()) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK);
    CHECK(fvm_movieclip_advance(context, root, 1) == FVM_OK);
    CHECK(fvm_movieclip_load_swf(context, &player[0], player.size(), "player", &child) == FVM_OK);
    FVM_ObjectRootScope keep_child(context, child);
    CHECK(fvm_movieclip_advance(context, child, 1) == FVM_OK);
    FVM_Value klass, direct, out;
    CHECK(resolve(root, "flash.permissions::PermissionStatus", klass) == FVM_OK);
    FVM_ObjectRootScope keep_class(context, klass.object);
    CHECK(call(root, Direct, 0, 0, direct) == FVM_OK && direct.object == klass.object);
    CHECK(fault(context, resolve(child, "flash.permissions::PermissionStatus", out), 1065));
    const char *keys[] = {"DENIED", "GRANTED", "ONLY_WHEN_IN_USE", "UNKNOWN"};
    const char *values[] = {"denied", "granted", "onlyWhenInUse", "unknown"};
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        CHECK(trait(root, klass, keys[i], values[i]) && trait(child, klass, keys[i], 0));
    }
    CHECK(fault(context, call(child, Construct, 1, &klass, out), 1069));
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(permission_event(context, root, child));
    FVM_Value camera, mic;
    CHECK(resolve(root, "flash.media::Camera", camera) == FVM_OK);
    FVM_ObjectRootScope keep_camera(context, camera.object);
    CHECK(resolve(root, "flash.media::Microphone", mic) == FVM_OK);
    FVM_ObjectRootScope keep_mic(context, mic.object);
    CHECK(trait(root, camera, "permissionStatus", "denied") && trait(child, camera, "permissionStatus", 0));
    CHECK(trait(root, mic, "permissionStatus", "denied") && trait(child, mic, "permissionStatus", 0));
    CHECK(fvm_avm1_set_camera_source(context, "camera") == FVM_OK);
    CHECK(trait(root, camera, "permissionStatus", "granted") && trait(root, mic, "permissionStatus", "denied"));
    CHECK(fvm_avm1_set_microphone_source(context, "microphone") == FVM_OK);
    CHECK(fvm_avm1_set_camera_source(context, 0) == FVM_OK);
    CHECK(trait(root, camera, "permissionStatus", "denied") && trait(root, mic, "permissionStatus", "granted"));
    CHECK(fvm_avm1_set_microphone_source(context, 0) == FVM_OK);
    CHECK(trait(root, mic, "permissionStatus", "denied"));
    return true;
}
}


/* EN: Run all three AIR profiles in both execution modes and verify native entry.
 * RU: Прогнать все три профиля AIR в обоих режимах и проверить нативный вход. */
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
    bool ok = true;
    for (size_t i = 0; i < 6 && ok; ++i)
    {
        FVM_Context *context = 0;
        const FVM_ExecutionMode mode = i % 2 ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        ok = fvm_context_create(runtime, &context) == FVM_OK &&
            fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP23) == FVM_OK &&
            fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
            fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
            run(context, versions[i/2], profiles[i/2]) &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
        std::printf("AIR permission traits SWF%u mode=%d %s\n", versions[i/2], mode, ok ? "PASS" : "FAIL");
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
    return ok ? 0 : 1;
}
