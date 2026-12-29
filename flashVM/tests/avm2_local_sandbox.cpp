/* Copyright (c) 2026 bhgv
 * [GC:] EN: Guest sandbox selection, VFS admission, owner bridge and
 * socket decisions for a parent and an independently loaded movie.
 * RU: Выбор режима защиты гостя, допуск VFS, хоста и сокетов для
 * корневого и независимо загруженного фильмов.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/script.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/avm1_connections.h"
#include "flashvm/avm1_external.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "sandbox:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;


/* EN: One ABC closure per operation. / RU: Одно замыкание ABC на операцию. */
enum Closure
{
    Sandbox = 1, /* Security.sandboxType / Режим. */
    Display,     /* Loader / Фильм. */
    Data,        /* URLLoader / Данные. */
    Stream,      /* URLStream / Поток. */
    Available,   /* ExternalInterface.available / Наличие хоста. */
    External,    /* ExternalInterface.call / Вызов хоста. */
    Socket,      /* Socket.connect / Подключение. */
    Xml,         /* XMLSocket.connect / Текстовый сокет. */
    XmlCtor,     /* XMLSocket(host, port) / Подключение конструктором. */
    End          /* Slot count / Число слотов. */
};


/* EN: Build independent ABC for version using real class and method QNames.
 * RU: Собрать независимый ABC для version с именами классов и методов. */
Bytes film(unsigned char version)
{
    const char *names[] = {"flash.system","Security","sandboxType","flash.display","Loader",
        "flash.net","URLLoader","URLStream","URLRequest","load","flash.external",
        "ExternalInterface","available","call","Socket","connect","XMLSocket",
        "sandbox","display","data","stream","availableHost","hostCall","socketTest","xmlTest","xmlNew"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,27};
    Bytes abc(prefix, prefix + sizeof(prefix));
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char ns[] = {6,0x16,0,0x16,1,0x16,4,0x16,6,0x16,11,0,27};
    abc.insert(abc.end(), ns, ns + sizeof(ns));
    for (unsigned char i = 1; i < 27; ++i)
    {
        const unsigned char space = i == 2 ? 2 : i == 5 ? 3 : (i >= 7 && i <= 9) || i == 15 || i == 17 ? 4 : i == 12 ? 5 : 1;
        const unsigned char name[] = {7, space, i};
        abc.insert(abc.end(), name, name + sizeof(name));
    }
    abc.push_back(End);
    for (unsigned char i = 0; i < End; ++i)
    {
        abc.push_back(i ? 1 : 0);
        abc.insert(abc.end(), i ? 4 : 3, 0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(), script, script + sizeof(script));
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(17+i),0,i,0,0};
        abc.insert(abc.end(), trait, trait + sizeof(trait));
        const unsigned char code[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(), code, code + sizeof(code));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc, 0, 2, 1, 0, 1, &init[0], init.size());
    const unsigned char sandbox[] = {0x60,2,0x66,3,0x48};
    body(abc, Sandbox, 1, 2, 1, 1, sandbox, sizeof(sandbox));
    const unsigned char classes[] = {5,7,8};
    for (unsigned char i = Display; i <= Stream; ++i)
    {
        const unsigned char load[] = {0x60,classes[i-Display],0x42,0,0x60,9,0xd1,0x42,1,0x4f,10,1,0x47};
        body(abc, i, 3, 2, 1, 1, load, sizeof(load));
    }
    const unsigned char available[] = {0x60,12,0x66,13,0x48};
    const unsigned char external[] = {0x60,12,0xd1,0x46,14,1,0x48};
    const unsigned char socket[] = {0x60,15,0x42,0,0xd1,0x25,0x80,0x10,0x4f,16,2,0x47};
    body(abc, Available, 1, 2, 1, 1, available, sizeof(available));
    body(abc, External, 2, 2, 1, 1, external, sizeof(external));
    body(abc, Socket, 3, 2, 1, 1, socket, sizeof(socket));
    const unsigned char xml[] = {0x60,17,0x42,0,0xd1,0x25,0x80,0x10,0x4f,16,2,0x47};
    const unsigned char ctor[] = {0x60,17,0xd1,0x25,0x80,0x10,0x42,2,0x48};
    body(abc, Xml, 3, 2, 1, 1, xml, sizeof(xml));
    body(abc, XmlCtor, 3, 2, 1, 1, ctor, sizeof(ctor));
    return movie(abc, 0, false, version);
}


/* [GC:] EN: Invoke one rooted closure with a literal string in its own movie.
 * RU: Вызвать удерживаемое замыкание с литералом в его фильме. */
FVM_Result call(FVM_Object *clip, Closure method, const char *text, FVM_Value &out)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver, arg;
    fvm_value_undefined(&receiver);
    fvm_value_string(&arg, text);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner, plan->entries[0].state.values[method].object,
        receiver, 1, &arg, 1024*1024, 0, work, out);
}


/* EN: Count only explicitly authorized operations without real network I/O.
 * RU: Считать только разрешённые вызовы без реального сетевого обмена. */
struct Probe
{
    unsigned int calls;     /* Host calls / Вызовы хоста. */
    unsigned int requests;  /* Socket checks / Проверки сокета. */
    const char *expected;   /* Calling URL / Адрес вызывающего. */
};


/* EN: Approve the exact test method and calling source. Copy no VM pointers.
 * RU: Разрешить тестовый метод для точного адреса. Не копировать ссылки VM. */
FVM_Result host(FVM_Context *, unsigned int op, const char *source, const char *name,
    unsigned int count, const FVM_Value *, FVM_Value *out, void *data)
{
    Probe &probe = *static_cast<Probe *>(data);
    if (op != FVM_AVM1_EXTERNAL_CALL || std::strcmp(name, "ping") || count ||
        std::strcmp(source, probe.expected))
    {
        return FVM_UNSUPPORTED;
    }
    ++probe.calls;
    fvm_value_number(out, 42);
    return FVM_OK;
}


/* EN: Record the correct owner origin and deny every actual connection.
 * RU: Отметить правильный источник и отклонить любое соединение. */
int deny(void *data, const char *source, const char *hostname, unsigned int port)
{
    Probe &probe = *static_cast<Probe *>(data);
    if (!std::strcmp(source, probe.expected) && !std::strcmp(hostname, "example.invalid") && port == 2048)
    {
        ++probe.requests;
    }
    return 0;
}


/* EN: Consume the expected denial without hiding other statuses.
 * RU: Снять ожидаемый отказ с проверкой результата. */
bool blocked(FVM_Context *context, FVM_Result result)
{
    FVM_Value error, code;
    return result == FVM_EXCEPTION && fvm_exception_get(context, &error) == FVM_OK &&
        error.type == FVM_VALUE_OBJECT && fvm_object_get(context, error.object, "errorID", &code) == FVM_OK &&
        code.type == FVM_VALUE_NUMBER && code.number == 2148 && fvm_exception_clear(context) == FVM_OK;
}


/* [GC:] EN: Check sandbox and verify denied paths never queue work or enter
 * a socket policy or container callback. All sources are borrowed literals.
 * RU: Сверить режим и отсутствие задач, вызовов хоста и политики сокетов
 * при отказе. Адреса заимствованы из литералов. */
bool inspect(FVM_Object *clip, const char *type, bool files, bool bridge, Probe &probe)
{
    FVM_Context *context = clip->owner;
    FVM_Value out;
    CHECK(call(clip, Sandbox, "", out) == FVM_OK && out.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&out) == std::strlen(type) && !std::memcmp(out.string, type, std::strlen(type)));
    const size_t before = context->avm2_loads.size();
    for (int i = Display; i <= Stream; ++i)
    {
        const FVM_Result status = call(clip, static_cast<Closure>(i), "local.dat", out);
        CHECK(files ? status == FVM_OK : blocked(context, status));
    }
    CHECK(context->avm2_loads.size() == before + (files ? 3U : 0U));
    CHECK(call(clip, Available, "", out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !!out.boolean == bridge);
    const unsigned int calls = probe.calls;
    const FVM_Result invoked = call(clip, External, "ping", out);
    CHECK(bridge ? invoked == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 42 : blocked(context, invoked));
    CHECK(probe.calls == calls + (bridge ? 1U : 0U));
#ifdef OS_PORTS
    const unsigned int requests = probe.requests;
    const FVM_Result connected = call(clip, Socket, "example.invalid", out);
    CHECK(bridge ? connected == FVM_OK : blocked(context, connected));
    const FVM_Result xml = call(clip, Xml, "example.invalid", out);
    CHECK(bridge ? xml == FVM_OK : blocked(context, xml));
    const FVM_Result ctor = call(clip, XmlCtor, "example.invalid", out);
    CHECK(bridge ? ctor == FVM_OK : blocked(context, ctor));
    CHECK(probe.requests == requests + (bridge ? 3U : 0U));
#endif
    return true;
}


/* [GC:] EN: Configure before loading. Test independent parent and child source
 * metadata, with a remote child even when local trust is explicitly granted.
 * RU: Настроить до загрузки. Проверить разные источники корня и потомка,
 * включая удалённого потомка при явном локальном доверии. */
bool run(FVM_Context *context, FVM_AVM2LocalSandbox mode, unsigned char version,
    FVM_AVM2ApiProfile profile, Probe &probe)
{
    const Bytes main = film(version);
    const Bytes sub = film(version == 34 ? 33 : 34);
    FVM_Object *root = 0, *child = 0;
    const char home[] = "home.swf";
    const char other[] = "https://second.example/child.swf";
    CHECK(fvm_context_set_avm2_api_profile(context, profile) == FVM_OK &&
        fvm_context_set_avm2_local_sandbox(context, mode) == FVM_OK &&
        fvm_load_memory(context, &main[0], main.size()) == FVM_OK &&
        fvm_context_set_avm2_local_sandbox(context, FVM_AVM2_LOCAL_TRUSTED) == FVM_INVALID_ARGUMENT &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_movieclip_set_source(context, root, home, sizeof(home)-1) == FVM_OK &&
        fvm_movieclip_advance(context, root, 1) == FVM_OK &&
        fvm_movieclip_load_swf(context, &sub[0], sub.size(), "child", &child) == FVM_OK);
    FVM_ObjectRootScope retained(context, child);
    CHECK(fvm_movieclip_set_source(context, child, other, sizeof(other)-1) == FVM_OK &&
        fvm_movieclip_advance(context, child, 1) == FVM_OK &&
        fvm_avm1_set_external_host(context, host, &probe) == FVM_OK &&
        fvm_avm1_set_xml_socket_policy(context, deny, &probe) == FVM_OK);
    const bool legacy = mode == FVM_AVM2_LOCAL_AUTO && version < 34 && profile != FVM_AVM2_API_FP23;
    const bool file = mode == FVM_AVM2_LOCAL_FILE;
    const bool trusted = mode == FVM_AVM2_LOCAL_TRUSTED;
    probe.expected = home;
    CHECK(inspect(root, trusted ? "localTrusted" : file || legacy ? "localWithFile" : "localWithNetwork",
        file || trusted || legacy, !file, probe));
    probe.expected = other;
    CHECK(inspect(child, "remote", false, true, probe));
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    return true;
}
}


/* EN: Run both engines with independent contexts. Return failure on any mismatch.
 * RU: Запустить оба движка с отдельными контекстами. Любое расхождение даёт ошибку. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP22,FVM_AVM2_API_FP23};
    bool ok = true;
    for (unsigned int i = 0; i < 48 && ok; ++i)
    {
        FVM_Context *context = 0;
        Probe probe = {0,0,0};
        const FVM_ExecutionMode engine = i % 2 ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
        ok = fvm_context_create(runtime, &context) == FVM_OK && fvm_execution_set_mode(context, engine, 0) == FVM_OK &&
            run(context, static_cast<FVM_AVM2LocalSandbox>((i / 2) % 4),
                i % 16 < 8 ? 33 : 34, profiles[i / 16], probe);
        if (!ok)
        {
            std::fprintf(stderr, "case %u\n", i);
        }
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS 48 local/remote sandbox pairs (JIT %d)\n", fvm_jit_available());
    }
    return ok ? 0 : 1;
}
