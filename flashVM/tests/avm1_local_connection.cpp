/* Copyright (c) 2026 bhgv
 * EN: Verify LocalConnection routing, AMF0 identity, authorization and owner-side lifetimes.
 * RU: Проверить маршрутизацию LocalConnection, AMF0, допуск и время жизни у владельца.
 */
#include "avm1_connection_fixture.hpp"

namespace
{
using namespace avm1_connection_test;

struct Trace
{
    unsigned int received;
    unsigned int receipts;
    unsigned int rejected;
    unsigned int allowed;
};


/* EN: Count a sender receipt after reading its level. / RU: Учесть ответ отправителю после чтения level. */
FVM_Result status(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *data)
{
    Trace *trace = static_cast<Trace *>(data);
    FVM_Value level;
    check(argc == 1 && argv->type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, argv->object, "level", &level) == FVM_OK, "onStatus payload");
    check(equal(level, "status") || equal(level, "error"), "onStatus level");
    ++trace->receipts;
    if (equal(level, "error"))
    {
        ++trace->rejected;
    }
    return FVM_OK;
}


/* EN: Accept only the designated unencrypted sending domain. / RU: Допустить указанный домен отправителя. */
FVM_Result allow(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *out, void *data)
{
    ++static_cast<Trace *>(data)->allowed;
    fvm_value_boolean(out, argc == 1 && equal(argv[0], "sender.example"));
    return FVM_OK;
}


/* EN: Validate a snapshot in the recipient heap and optionally record an empty call.
 * RU: Проверить снимок в куче получателя или зарегистрировать вызов без аргументов. */
FVM_Result receive(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *data)
{
    ++static_cast<Trace *>(data)->received;
    if (argc)
    {
        FVM_Value marker, cycle;
        check(argc == 2 && argv[0].type == FVM_VALUE_OBJECT && argv[1].type == FVM_VALUE_OBJECT &&
            argv[0].object == argv[1].object, "AMF0 identity across arguments");
        check(fvm_object_get(context, argv[0].object, "marker", &marker) == FVM_OK && equal(marker, "before"),
            "arguments snapshotted at send");
        check(fvm_object_get(context, argv[0].object, "cycle", &cycle) == FVM_OK &&
            cycle.type == FVM_VALUE_OBJECT && cycle.object == argv[0].object, "cycle in receiving heap");
    }
    return FVM_OK;
}


/* EN: Queue a call by channel; report acceptance. / RU: Поставить вызов в очередь и вернуть успех. */
bool send(FVM_Context *context, FVM_Object *sender, const char *channel, const char *method = "receive")
{
    const FVM_Value args[] = {text(channel), text(method)};
    return call(context, sender, "send", 2, args).boolean != 0;
}


/* EN: Register the requested name. / RU: Зарегистрировать запрошенное имя. */
bool connect(FVM_Context *context, FVM_Object *receiver, const char *channel)
{
    const FVM_Value arg = text(channel);
    return call(context, receiver, "connect", 1, &arg).boolean != 0;
}


/* EN: Check version gate and same-owner asynchronous routing. / RU: Проверить версии и локальную маршрутизацию. */
void same_owner(FVM_Runtime *vm)
{
    FVM_Context *old = context(vm, "old.swf", 5);
    FVM_Value klass;
    check(fvm_get_global(old, "LocalConnection", &klass) == FVM_OK && klass.type == FVM_VALUE_UNDEFINED,
        "hide LocalConnection in SWF 5");
    fvm_context_destroy(old);

    FVM_Context *owner = context(vm, "local.swf");
    FVM_Object *first = instance(owner, "LocalConnection"), *next = instance(owner, "LocalConnection");
    FVM_Object *sender = instance(owner, "LocalConnection");
    Trace trace = {0, 0, 0, 0};
    check(equal(call(owner, first, "domain"), "localhost"), "local movie domain");
    check(fvm_object_define_method_rooted(owner, next, "receive", receive, &trace, 0) == FVM_OK &&
        fvm_object_define_method_rooted(owner, sender, "onStatus", status, &trace, 0) == FVM_OK, "install handlers");
    check(!connect(owner, first, "localhost:Inbox"), "reject qualified connect");
    check(connect(owner, first, "Inbox") && !connect(owner, next, "inBOX"), "exclusive case-insensitive route");
    check(!send(owner, sender, "Inbox", "ConNecT") && send(owner, sender, "LOCALHOST:inbox"), "protect methods");
    call(owner, first, "close");
    check(connect(owner, next, "Inbox"), "rebind before delivery");
    check(!trace.received && !trace.receipts, "send does not dispatch inline");
    check(fvm_advance(owner, 0) == FVM_OK && trace.received == 1 && trace.receipts == 1 && !trace.rejected,
        "rebound receiver delivered at idle");
    call(owner, next, "close");
    check(send(owner, sender, "_late") && connect(owner, next, "_late"), "connect after send");
    check(fvm_advance(owner, 1000) == FVM_OK && trace.received == 1 && trace.receipts == 2 && trace.rejected == 1,
        "late registration stays unreachable");
    check(send(owner, sender, "localhost:_late") && send(owner, sender, "_LATE"), "global underscore channel");
    check(fvm_advance(owner, 1000) == FVM_OK && trace.received == 2 && trace.receipts == 4 && trace.rejected == 2,
        "qualified underscore is a distinct route");
    check(fvm_object_define_method_rooted(owner, next, "allowDomain", allow, &trace, 0) == FVM_OK &&
        send(owner, sender, "_late") && fvm_advance(owner, 0) == FVM_OK && trace.allowed == 1 &&
        trace.received == 2 && trace.receipts == 5 && trace.rejected == 3, "allowDomain can deny a same-domain sender");
    fvm_context_destroy(owner);
}


/* EN: Compare SWF 6 superdomains with exact hostnames in SWF 7.
 * RU: Сравнить супердомены SWF 6 с точными именами узлов в SWF 7. */
void legacy_domains(FVM_Runtime *vm)
{
    FVM_Context *origin = context(vm, "http://a.example.test/movie.swf", 6);
    FVM_Context *target = context(vm, "http://b.example.test/movie.swf", 6);
    FVM_Context *modern = context(vm, "http://b.example.test/movie.swf", 7);
    FVM_Object *sender = instance(origin, "LocalConnection"), *receiver = instance(target, "LocalConnection");
    FVM_Object *exact = instance(modern, "LocalConnection");
    Trace trace = {0, 0, 0, 0};
    check(equal(call(origin, sender, "domain"), "example.test") &&
        equal(call(modern, exact, "domain"), "b.example.test"), "versioned domains");
    check(fvm_object_define_method_rooted(target, receiver, "receive", receive, &trace, 0) == FVM_OK &&
        connect(target, receiver, "mail") && connect(modern, exact, "mail"), "distinct versioned namespaces");
    check(send(origin, sender, "mail") && fvm_advance(origin, 0) == FVM_OK && fvm_advance(target, 0) == FVM_OK &&
        trace.received == 1, "SWF 6 uses a common superdomain");
    fvm_context_destroy(target);
    fvm_context_destroy(origin);
    fvm_context_destroy(modern);
}


/* EN: Check independent owner delivery, secure admission and teardown receipts.
 * RU: Проверить доставку отдельным владельцам, HTTPS-допуск и ответы при закрытии. */
void cross_context(FVM_Runtime *vm)
{
    FVM_Context *origin = context(vm, "http://sender.example/movie.swf");
    FVM_Context *target = context(vm, "https://TARGET.example/movie.swf");
    FVM_Object *sender = instance(origin, "LocalConnection"), *receiver = instance(target, "LocalConnection");
    Trace trace = {0, 0, 0, 0};
    check(equal(call(target, receiver, "domain"), "target.example"), "normalize remote domain");
    check(connect(target, receiver, "receiver"), "bind secure receiver");
    check(fvm_object_define_method_rooted(target, receiver, "receive", receive, &trace, 0) == FVM_OK &&
        fvm_object_define_method_rooted(target, receiver, "allowDomain", allow, &trace, 0) == FVM_OK &&
        fvm_object_define_method_rooted(origin, sender, "onStatus", status, &trace, 0) == FVM_OK, "install handlers");
    check(send(origin, sender, "target.example:receiver") && fvm_advance(origin, 0) == FVM_OK &&
        !trace.received && !trace.receipts, "other context must poll its own inbox");
    check(fvm_advance(target, 0) == FVM_OK && fvm_advance(origin, 0) == FVM_OK && trace.receipts == 1 &&
        trace.rejected == 1 && !trace.allowed, "insecure origin requires explicit HTTPS admission");
    check(fvm_object_define_method_rooted(target, receiver, "allowInsecureDomain", allow, &trace, 0) == FVM_OK,
        "install insecure-origin policy");

    FVM_Value args[] = {text("target.example:receiver"), text("receive"), text(""), text("")};
    args[2].type = FVM_VALUE_OBJECT;
    args[2].object = instance(origin, "Object");
    args[3] = args[2];
    FVM_Value marker = text("before");
    check(fvm_object_set(origin, args[2].object, "marker", &marker) == FVM_OK &&
        fvm_object_set(origin, args[2].object, "cycle", args + 2) == FVM_OK, "prepare cyclic data");
    check(call(origin, sender, "send", 4, args).boolean, "send copied graph");
    marker = text("after");
    check(fvm_object_set(origin, args[2].object, "marker", &marker) == FVM_OK, "mutate original after send");
    check(fvm_advance(origin, 0) == FVM_OK && fvm_advance(target, 0) == FVM_OK && fvm_advance(origin, 0) == FVM_OK &&
        trace.allowed == 1 && trace.received == 1 && trace.receipts == 2 && trace.rejected == 1, "deliver exact snapshot");
    check(send(origin, sender, "target.example:receiver") && fvm_advance(origin, 0) == FVM_OK,
        "queue send before receiver teardown");
    fvm_context_destroy(target);
    check(fvm_advance(origin, 0) == FVM_OK && trace.receipts == 3 && trace.rejected == 2, "receipt on recipient teardown");
    fvm_context_destroy(origin);
}
}


/* EN: Run the route scenarios. / RU: Выполнить сценарии маршрутизации. */
int main()
{
    FVM_Runtime *vm = runtime();
    same_owner(vm);
    legacy_domains(vm);
    cross_context(vm);
    fvm_runtime_destroy(vm);
    return EXIT_SUCCESS;
}
