/* Copyright (c) 2026 bhgv
 * EN: Exchange AVM1 arguments and receipts between two fresh Linux runtimes.
 * RU: Обмен аргументами AVM1 и ответами между двумя процессами Linux.
 */
#include "avm1_connection_fixture.hpp"

#if defined(LINUX) && defined(OS_PORTS)
#include <sys/wait.h>
#include <unistd.h>
#include "../ports/thread_port.h"
#include "../ports/local_ipc.h"

namespace
{
using namespace avm1_connection_test;

struct Trace
{
    const char *channel;   /* Borrowed receiver name for rebind during authorization. */
    unsigned int received; /* Invoked and validated recipient calls. */
    unsigned int checked;  /* Sender origins inspected by allowDomain. */
    unsigned int accepted; /* Successful acknowledgements on the sender. */
    unsigned int denied;   /* Denials on the sender. */
    bool rebound;          /* The same receiver was successfully registered again. */
};


/* EN: Admit only one origin. During its second delivery, replace the same object's binding.
 * RU: Допускать только один источник. При второй доставке заменить привязку того же объекта. */
FVM_Result allow(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *out,
    void *data)
{
    Trace &trace = *static_cast<Trace *>(data);
    ++trace.checked;
    const bool authorized = argc == 1 && equal(argv[0], "sender.example");
    if (authorized && trace.checked == 3)
    {
        const FVM_Value name = text(trace.channel);
        call(context, self, "close");
        check(call(context, self, "connect", 1, &name).boolean, "rebind the same receiver inside allowDomain");
        trace.rebound = true;
    }
    fvm_value_boolean(out, authorized);
    return FVM_OK;
}


/* EN: Verify an aliased AMF0 snapshot received in its own heap.
 * RU: Проверить снимок AMF0 с общей ссылкой в куче получателя. */
FVM_Result receive(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *data)
{
    Trace &trace = *static_cast<Trace *>(data);
    FVM_Value marker;
    check(argc == 2 && argv[0].type == FVM_VALUE_OBJECT &&
        argv[1].type == FVM_VALUE_OBJECT && argv[0].object == argv[1].object &&
        fvm_object_get(context, argv[0].object, "marker", &marker) == FVM_OK && equal(marker, "copied"),
        "receive owned AMF0 snapshot");
    ++trace.received;
    return FVM_OK;
}


/* EN: Count an admission or error reported by the remote receiver.
 * RU: Учесть допуск или ошибку, полученные от удалённого слушателя. */
FVM_Result status(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *data)
{
    Trace &trace = *static_cast<Trace *>(data);
    FVM_Value level;
    check(argc == 1 && argv[0].type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, argv[0].object, "level", &level) == FVM_OK, "read the receipt level");
    if (equal(level, "status"))
    {
        ++trace.accepted;
    }
    else
    {
        check(equal(level, "error"), "recognize status level");
        ++trace.denied;
    }
    return FVM_OK;
}


/* EN: Poll one context and leave scheduling time to the other process.
 * RU: Опросить контекст, дав время на работу другому процессу. */
void tick(FVM_Context *owner)
{
    check(fvm_advance(owner, 0) == FVM_OK, "poll LocalConnection on the owner");
    fvm_port_thread_sleep_us(1000);
}


/* EN: Bind the child receiver and process acceptance, denial and rebind.
 * RU: Зарегистрировать получателя и обработать допуск, отказ и повторную привязку. */
void child(const char *channel, int ready)
{
    FVM_Runtime *vm = runtime();
    FVM_Context *owner = context(vm, "https://receiver.example/movie.swf");
    FVM_Object *listener = instance(owner, "LocalConnection");
    Trace trace = {channel, 0, 0, 0, 0, false};
    const FVM_Value name = text(channel);
    check(fvm_avm1_enable_local_connection_ipc(owner) == FVM_OK &&
        fvm_object_define_method_rooted(owner, listener, "receive", receive, &trace, 0) == FVM_OK &&
        fvm_object_define_method_rooted(owner, listener, "allowDomain", allow, &trace, 0) == FVM_OK &&
        call(owner, listener, "connect", 1, &name).boolean, "bind process receiver");
    check(write(ready, "1", 1) == 1, "announce receiver readiness");
    close(ready);
    while (trace.checked < 3)
    {
        tick(owner);
    }
    check(trace.received == 1 && trace.rebound, "dispatch only the authorized delivery whose binding survived");
    fvm_context_destroy(owner);
    fvm_runtime_destroy(vm);
}


/* EN: Observe a successful delivery and denials by origin and rebind in the owning contexts.
 * RU: Наблюдать доставку и отказы по источнику и перепривязке в контекстах-владельцах. */
void parent(const char *channel, pid_t pid)
{
    FVM_Runtime *vm = runtime();
    FVM_Context *owner = context(vm, "https://sender.example/movie.swf");
    FVM_Context *other = context(vm, "https://unknown.example/movie.swf");
    FVM_Object *sender = instance(owner, "LocalConnection");
    FVM_Object *unknown = instance(other, "LocalConnection");
    FVM_Object *object = instance(owner, "Object");
    Trace trace = {0, 0, 0, 0, 0, false};
    check(fvm_avm1_enable_local_connection_ipc(owner) == FVM_OK &&
        fvm_avm1_enable_local_connection_ipc(other) == FVM_OK &&
        fvm_object_define_method_rooted(owner, sender, "onStatus", status, &trace, 0) == FVM_OK &&
        fvm_object_define_method_rooted(other, unknown, "onStatus", status, &trace, 0) == FVM_OK, "setup senders");
    const FVM_Value name = text(channel), before = text("copied"), after = text("changed");
    FVM_Value shared;
    fvm_value_undefined(&shared);
    shared.type = FVM_VALUE_OBJECT;
    shared.object = object;
    const FVM_Value args[] = {name, text("receive"), shared, shared};
    check(!call(owner, sender, "connect", 1, &name).boolean, "channel is exclusive across processes");
    check(fvm_object_set(owner, object, "marker", &before) == FVM_OK &&
        call(owner, sender, "send", 4, args).boolean && call(other, unknown, "send", 2, args).boolean &&
        fvm_object_set(owner, object, "marker", &after) == FVM_OK, "queue and mutate arguments");
    check(!trace.accepted && !trace.denied, "receipts are asynchronous");
    while (trace.accepted + trace.denied < 2)
    {
        tick(owner);
        tick(other);
    }
    check(trace.accepted == 1 && trace.denied == 1, "observe normal acceptance and domain denial");
    check(fvm_object_set(owner, object, "marker", &before) == FVM_OK &&
        call(owner, sender, "send", 4, args).boolean, "queue a request whose authorization replaces the binding");
    while (trace.accepted + trace.denied < 3)
    {
        tick(owner);
    }
    int result = 0;
    check(trace.accepted == 1 && trace.denied == 2 && waitpid(pid, &result, 0) == pid && WIFEXITED(result) &&
        WEXITSTATUS(result) == 0, "deny a request accepted by a replaced binding");
    check(call(owner, sender, "connect", 1, &name).boolean, "rebind after process exits");
    fvm_context_destroy(other);
    fvm_context_destroy(owner);
    fvm_runtime_destroy(vm);
}
}
#endif


/* EN: Start a second owner before any thread or runtime exists.
 * RU: Запустить второго владельца до создания потока или runtime. */
int main()
{
#if defined(LINUX) && defined(OS_PORTS)
    using namespace avm1_connection_test;
    if (!fvm_port_local_ipc_available())
    {
        FVM_Runtime *vm = runtime();
        FVM_Context *owner = context(vm, "local.swf");
        check(fvm_avm1_enable_local_connection_ipc(owner) == FVM_UNSUPPORTED,
            "a restricted host keeps in-runtime LocalConnection");
        fvm_context_destroy(owner);
        fvm_runtime_destroy(vm);
        return 77;
    }
    int ready[2];
    char upper[80], lower[80], token = 0;
    std::sprintf(upper, "_fvm-ipc-%ld-M\303\211", static_cast<long>(getpid()));
    std::sprintf(lower, "_fvm-ipc-%ld-m\303\251", static_cast<long>(getpid()));
    check(pipe(ready) == 0, "create readiness pipe");
    const pid_t pid = fork();
    check(pid >= 0, "start second process");
    alarm(9);
    if (!pid)
    {
        close(ready[0]);
        child(upper, ready[1]);
        return EXIT_SUCCESS;
    }
    close(ready[1]);
    check(read(ready[0], &token, 1) == 1 && token == '1', "wait for child receiver");
    close(ready[0]);
    parent(lower, pid);
#else
    using namespace avm1_connection_test;
    FVM_Runtime *vm = runtime();
    FVM_Context *owner = context(vm, "local.swf");
    check(fvm_avm1_enable_local_connection_ipc(owner) == FVM_UNSUPPORTED, "IPC unavailable in this build");
    fvm_context_destroy(owner);
    fvm_runtime_destroy(vm);
#endif
    return EXIT_SUCCESS;
}
