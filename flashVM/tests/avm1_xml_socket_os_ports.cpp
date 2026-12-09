/* Copyright (c) 2026 bhgv
 * EN: Exercise XMLSocket framing, idle callbacks and local close with a real loopback peer.
 * RU: Проверить кадрирование XMLSocket, события в простое и закрытие с узлом loopback.
 */
#include "avm1_connection_fixture.hpp"
#include "network_port.h"
#include "../src/standard/connection/xml_socket_policy.hpp"
#include "thread_port.h"

namespace
{
using namespace avm1_connection_test;

struct Server
{
    FVM_PortSocket *listener; /* Borrowed by worker through join. */
    bool xml;                 /* Second run tests default XML dispatch and close. */
    bool exchanged;           /* Read by owner after join. */
};

struct Trace
{
    unsigned int connected;
    unsigned int failed;
    unsigned int closed;
    unsigned int data;
    unsigned int xml;
    bool use_xml;
};


/* EN: Write all counted bytes on the peer thread. / RU: Записать все байты в потоке тестового узла. */
bool write(FVM_PortSocket *socket, const char *bytes, size_t count)
{
    while (count)
    {
        const long sent = fvm_port_socket_send(socket, bytes, count);
        if (sent <= 0)
        {
            return false;
        }
        bytes += sent;
        count -= static_cast<size_t>(sent);
    }
    return true;
}


/* EN: Read exactly the expected bytes with the peer receive timeout.
 * RU: Прочитать ожидаемые байты с ограничением времени приёма. */
bool read(FVM_PortSocket *socket, const char *expected, size_t count)
{
    char bytes[64];
    if (count > sizeof(bytes))
    {
        return false;
    }
    size_t read_count = 0;
    while (read_count < count)
    {
        const long received = fvm_port_socket_recv(socket, bytes + read_count, count - read_count);
        if (received <= 0)
        {
            return false;
        }
        read_count += static_cast<size_t>(received);
    }
    return !std::memcmp(bytes, expected, count);
}


/* EN: Send a complete frame followed by a partial one. Wait for its reply before sending the suffix.
 * RU: Отправить полный пакет с началом следующего и дождаться ответа перед отправкой хвоста. */
void peer(void *data)
{
    Server *server = static_cast<Server *>(data);
    FVM_PortSocket *socket = fvm_port_tcp_accept(server->listener, 3000);
    if (!socket)
    {
        return;
    }
    const char first[] = "go\0split";
    const char last[] = "-frame\0\0tail\0incomplete";
    const char documents[] = "<good><item /></good>\0<drop />";
    const char greeting[] = "ping";
    const char reply[] = "continue";
    if (server->xml)
    {
        server->exchanged = write(socket, documents, sizeof(documents));
    }
    else
    {
        server->exchanged = fvm_port_socket_timeout(socket, 3500) && read(socket, greeting, sizeof(greeting)) &&
            write(socket, first, sizeof(first) - 1) && read(socket, reply, sizeof(reply)) &&
            write(socket, last, sizeof(last) - 1);
    }
    fvm_port_socket_close(socket);
}


/* EN: Count authorization/connection results and send a counted NUL-framed greeting.
 * RU: Учесть результат соединения и отправить приветствие с разделителем NUL. */
FVM_Result connected(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *data)
{
    Trace *trace = static_cast<Trace *>(data);
    check(argc == 1 && argv->type == FVM_VALUE_BOOLEAN, "onConnect flag");
    if (argv->boolean)
    {
        ++trace->connected;
        if (!trace->use_xml)
        {
            const FVM_Value input = text("ping");
            call(context, self, "send", 1, &input);
        }
    }
    else
    {
        ++trace->failed;
    }
    return FVM_OK;
}


/* EN: Validate order, empty frames and delivery before the next frame arrives.
 * RU: Проверить порядок, пустые пакеты и доставку до прихода следующего пакета. */
FVM_Result raw(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *data)
{
    const char *const frames[] = {"go", "split-frame", "", "tail"};
    Trace *trace = static_cast<Trace *>(data);
    check(trace->connected == 1 && !trace->closed && trace->data < sizeof(frames) / sizeof(frames[0]) &&
        argc == 1 && equal(argv[0], frames[trace->data]), "onData frame and ordering");
    if (!trace->data++)
    {
        const FVM_Value input = text("continue");
        call(context, self, "send", 1, &input);
    }
    return FVM_OK;
}


/* EN: Verify the default XML conversion and close from inside its first handler.
 * RU: Проверить преобразование XML и закрыть сокет из первого обработчика. */
FVM_Result xml(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *data)
{
    Trace *trace = static_cast<Trace *>(data);
    ++trace->xml;
    check(trace->use_xml && trace->xml == 1 && trace->connected == 1 && argc == 1 &&
        argv->type == FVM_VALUE_OBJECT &&
        equal(call(context, argv->object, "toString"), "<good><item /></good>"), "onXML receives a document once");
    call(context, self, "close");
    return FVM_OK;
}


/* EN: Count peer EOF. / RU: Учесть закрытие соединения узлом. */
FVM_Result closed(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *data)
{
    ++static_cast<Trace *>(data)->closed;
    return FVM_OK;
}


/* EN: Admit only one loopback destination for the trusted file test.
 * RU: Разрешить один адрес loopback для теста доверенного локального файла. */
int permit(void *data, const char *source, const char *host, unsigned int port)
{
    const unsigned short *expected = static_cast<const unsigned short *>(data);
    return port == *expected && !std::strcmp(source, "local.swf") && !std::strcmp(host, "127.0.0.1");
}


/* EN: Test the default and explicit host policies, and pump the VM with zero elapsed frame time.
 * RU: Проверить стандартный и явный допуск, доставляя события без продвижения шкалы. */
void exchange(FVM_Runtime *vm, bool use_xml)
{
    unsigned short port = 0;
    Server server = {fvm_port_tcp_listen("127.0.0.1", 0, &port), use_xml, false};
    check(server.listener && port >= 1024, "loopback listener");
    FVM_Context *owner = context(vm, use_xml ? "local.swf" : "http://127.0.0.1/movie.swf");
    FVM_Object *socket = instance(owner, "XMLSocket");
    Trace trace = {0, 0, 0, 0, 0, use_xml};
    check(fvm_object_define_method_rooted(owner, socket, "onConnect", connected, &trace, 0) == FVM_OK &&
        fvm_object_define_method_rooted(owner, socket, "onClose", closed, &trace, 0) == FVM_OK &&
        fvm_object_define_method_rooted(owner, socket, "onXML", xml, &trace, 0) == FVM_OK, "bind socket handlers");
    FVM_Value args[] = {text("127.0.0.1"), text("")};
    fvm_value_number(args + 1, port);
    if (use_xml)
    {
        check(call(owner, socket, "connect", 2, args).boolean && !trace.failed, "queue local policy rejection");
        check(fvm_advance(owner, 0) == FVM_OK && trace.failed == 1 && !trace.connected && !trace.closed &&
            !fvm_port_tcp_accept(server.listener, 1), "default policy denies local TCP before socket creation");
        check(fvm_avm1_set_xml_socket_policy(owner, permit, &port) == FVM_OK, "install explicit host policy");
    }
    else
    {
        check(fvm_object_define_method_rooted(owner, socket, "onData", raw, &trace, 0) == FVM_OK, "override onData");
        fvm_value_undefined(args);
        args[0].type = FVM_VALUE_NULL;
    }

    FVM_PortThread *thread = fvm_port_thread_start(peer, &server);
    check(thread && call(owner, socket, "connect", 2, args).boolean && !trace.connected, "connect returns before events");
    int pending = 1;
    for (unsigned int i = 0; i < 4000 && pending; ++i)
    {
        check(fvm_avm1_poll_connections(owner, &pending) == FVM_OK, "idle socket poll");
        if (pending)
        {
            fvm_port_thread_sleep_us(1000);
        }
    }
    fvm_port_thread_join(thread);
    check(server.exchanged && !pending && trace.connected == 1, "completed loopback exchange");
    check(use_xml ? trace.xml == 1 && !trace.closed : trace.data == 4 && trace.closed == 1 && !trace.xml,
        "close from onXML suppresses queued frames and onClose; EOF follows complete raw frames");
    fvm_context_destroy(owner);
    fvm_port_socket_close(server.listener);
}


/* EN: Track a loopback policy probe served on a dedicated port.
 * RU: Учитывать запрос политики к выделенному порту loopback. */
struct PolicyPeer
{
    FVM_PortSocket *listener; /* Borrowed until the server joins. */
    const char *document;    /* Borrowed policy bytes with trailing NUL. */
    bool served;             /* Set by the worker, read after joining. */
};


/* EN: Verify the exact request and split the bounded policy response over two writes.
 * RU: Проверить точный запрос и отправить ограниченный ответ двумя порциями. */
void policy_peer(void *opaque)
{
    PolicyPeer &server = *static_cast<PolicyPeer *>(opaque);
    FVM_PortSocket *socket = fvm_port_tcp_accept(server.listener, 3000);
    if (socket)
    {
        const char request[] = "<policy-file-request />";
        const size_t size = std::strlen(server.document);
        server.served = fvm_port_socket_timeout(socket, 3500) && read(socket, request, sizeof(request)) &&
            write(socket, server.document, size / 2) &&
            write(socket, server.document + size / 2, size - size / 2 + 1U);
        fvm_port_socket_close(socket);
    }
}


/* EN: Resolve the staged System.security object via the public properties.
 * RU: Получить подготовленный System.security через открытые свойства. */
FVM_Object *security(FVM_Context *owner)
{
    FVM_Value system, namespace_value;
    check(fvm_get_global(owner, "System", &system) == FVM_OK && system.type == FVM_VALUE_OBJECT &&
        fvm_object_get(owner, system.object, "security", &namespace_value) == FVM_OK &&
        namespace_value.type == FVM_VALUE_OBJECT, "resolve System.security");
    return namespace_value.object;
}


/* EN: Reject a socket address regardless of registered policy files.
 * RU: Отклонить адрес сокета независимо от зарегистрированной политики. */
int deny(void *, const char *, const char *, unsigned int)
{
    return 0;
}


/* EN: Run one policy path with independent loopback policy and destination ports.
 * RU: Проверить один сценарий с независимыми портами политики и назначения на loopback. */
void policy_exchange(FVM_Runtime *vm, const char *rule, const char *registered_host, const char *source,
    bool host_denies, bool expect_probe, bool expect_success, unsigned char version = 8)
{
    unsigned short port = 0, policy_port = 0;
    FVM_PortSocket *listener = fvm_port_tcp_listen("127.0.0.1", 0, &port);
    FVM_PortSocket *policy = fvm_port_tcp_listen("127.0.0.1", 0, &policy_port);
    check(listener && policy && port >= 1024 && policy_port >= 1024, "create independent policy and data listeners");
    char document[512], url[96];
    std::sprintf(document, rule, static_cast<unsigned int>(port));
    std::sprintf(url, "xmlsocket://%s:%u", registered_host, static_cast<unsigned int>(policy_port));

    FVM_Context *owner = context(vm, source, version);
    FVM_Object *socket = instance(owner, "XMLSocket");
    Trace trace = {0, 0, 0, 0, 0, true};
    check(fvm_object_define_method_rooted(owner, socket, "onConnect", connected, &trace, 0) == FVM_OK &&
        fvm_object_define_method_rooted(owner, socket, "onClose", closed, &trace, 0) == FVM_OK,
        "define explicit policy connection handlers");
    const FVM_Value location = text(url);
    check(call(owner, security(owner), "loadPolicyFile", 1, &location).type == FVM_VALUE_UNDEFINED,
        "register policy without a return value");
    check(!fvm_port_tcp_accept(policy, 1), "policy registration performs no I/O");
    if (host_denies)
    {
        check(fvm_avm1_set_xml_socket_policy(owner, deny, 0) == FVM_OK, "install the host veto");
    }
    PolicyPeer peer = {policy, document, false};
    const bool expect_fallback = !expect_success && !host_denies && !std::strncmp(source, "http", 4);
    PolicyPeer fallback = {listener, "<cross-domain-policy/>", false};
    FVM_PortThread *target_policy = expect_fallback ? fvm_port_thread_start(policy_peer, &fallback) : 0;
    check(!expect_fallback || target_policy, "start the destination's policy probe responder");
    FVM_PortThread *thread = expect_probe ? fvm_port_thread_start(policy_peer, &peer) : 0;
    check(!expect_probe || thread, "start the native policy peer");
    FVM_Value args[] = {text("127.0.0.1"), text("")};
    fvm_value_number(args + 1, port);
    check(call(owner, socket, "connect", 2, args).boolean && !trace.connected && !trace.failed,
        "queue the policy-mediated connect before callbacks");

    int pending = 1;
    for (unsigned int i = 0; i < 4000 && !trace.connected && !trace.failed; ++i)
    {
        check(fvm_avm1_poll_connections(owner, &pending) == FVM_OK, "poll the explicit policy outcome");
        fvm_port_thread_sleep_us(1000);
    }
    if (thread)
    {
        fvm_port_thread_join(thread);
    }
    if (target_policy)
    {
        fvm_port_thread_join(target_policy);
    }
    check(fallback.served == expect_fallback, "the destination receives only a separate policy probe after rejection");
    check(peer.served == expect_probe && !fvm_port_tcp_accept(policy, 1), "only the matching policy peer was contacted");
    check(trace.connected == (expect_success ? 1U : 0U) && trace.failed == (expect_success ? 0U : 1U),
        "receive one policy-mediated onConnect result");
    FVM_PortSocket *client = fvm_port_tcp_accept(listener, 1);
    check((client != 0) == expect_success, "destination TCP follows successful authorization");
    if (client)
    {
        fvm_port_socket_close(client);
    }
    fvm_context_destroy(owner);
    fvm_port_socket_close(policy);
    fvm_port_socket_close(listener);
}


/* EN: Run an implicit destination or master policy without calling loadPolicyFile.
 * RU: Проверить автоматическую политику назначения или основную без loadPolicyFile. */
void automatic_exchange(FVM_Runtime *vm, bool use_master, const char *body, bool allowed)
{
    unsigned short port = 0, actual = 0;
    const unsigned short master_port = 843;
    FVM_PortSocket *master = use_master ? fvm_port_tcp_listen("127.0.0.1", master_port, &actual) : 0;
    if (use_master && !master)
    {
        std::puts("SKIP master policy fixture on port 843");
        return;
    }
    FVM_PortSocket *listener = fvm_port_tcp_listen("127.0.0.1", 0, &port);
    check(listener && port >= 1024, "create a separate destination listener for automatic policy");
    char document[512];
    std::sprintf(document, body, static_cast<unsigned int>(port));
    PolicyPeer peer = {use_master ? master : listener, document, false};
    FVM_PortThread *thread = fvm_port_thread_start(policy_peer, &peer);
    check(thread != 0, "start the automatic policy responder");

    FVM_Context *owner = context(vm, "http://source.example/movie.swf");
    FVM_Object *socket = instance(owner, "XMLSocket");
    Trace trace = {0, 0, 0, 0, 0, true};
    check(fvm_object_define_method_rooted(owner, socket, "onConnect", connected, &trace, 0) == FVM_OK,
        "define automatic policy result handler");
    FVM_Value args[] = {text("127.0.0.1"), text("")};
    fvm_value_number(args + 1, port);
    check(call(owner, socket, "connect", 2, args).boolean, "queue socket with no explicit registration");
    for (unsigned int i = 0; i < 4000 && !trace.connected && !trace.failed; ++i)
    {
        check(fvm_avm1_poll_connections(owner, 0) == FVM_OK, "poll owner for automatic policy result");
        fvm_port_thread_sleep_us(1000);
    }
    fvm_port_thread_join(thread);
    FVM_PortSocket *application = fvm_port_tcp_accept(listener, 1);
    check(peer.served && (application != 0) == allowed && trace.connected == (allowed ? 1U : 0U) &&
        trace.failed == (allowed ? 0U : 1U), "observe only the separately authorized application connection");
    if (application)
    {
        fvm_port_socket_close(application);
    }
    fvm_context_destroy(owner);
    fvm_port_socket_close(listener);
    if (master)
    {
        fvm_port_socket_close(master);
    }
}



/* EN: Probe an ephemeral master, isolating meta-policy coverage from the OS
 * privilege required to run an actual service on the standard port.
 * RU: Проверить основную метаполитику на временном порту, даже если
 * операционная система ограничивает запуск службы на стандартном порту. */
void master_exchange(const char *mode, bool master_allows, bool supplemental)
{
    unsigned short port = 0, master_port = 0;
    FVM_PortSocket *master = fvm_port_tcp_listen("127.0.0.1", 0, &master_port);
    FVM_PortSocket *listener = fvm_port_tcp_listen("127.0.0.1", 0, &port);
    check(master && listener && port >= 1024, "create ephemeral listeners for master policy enforcement");
    char document[512], service[6], target_policy[128];
    std::sprintf(document, "<cross-domain-policy><site-control permitted-cross-domain-policies='%s'/>"
        "<allow-access-from domain='%s' to-ports='%u'/></cross-domain-policy>", mode,
        master_allows ? "source.example" : "other.example", static_cast<unsigned int>(port));
    std::sprintf(target_policy, "<cross-domain-policy><allow-access-from domain='*' to-ports='%u'/>"
        "</cross-domain-policy>", static_cast<unsigned int>(port));
    std::sprintf(service, "%u", static_cast<unsigned int>(port));
    PolicyPeer peer = {master, document, false}, fallback = {listener, target_policy, false};
    FVM_PortThread *thread = fvm_port_thread_start(policy_peer, &peer);
    FVM_PortThread *target = supplemental ? fvm_port_thread_start(policy_peer, &fallback) : 0;
    check(thread && (!supplemental || target), "serve the master and optional supplemental policy");

    const FVM_XmlSocketPolicyProbe request = {{0}, 0, "source.example", false, master_port};
    FVM_NetSocket *application = fvm_xml_socket_policy_open("127.0.0.1", service, port, request, 0);
    fvm_port_thread_join(thread);
    if (target)
    {
        fvm_port_thread_join(target);
    }
    const bool success = (master_allows && std::strcmp(mode, "none")) || supplemental;
    const bool connected = application != 0;
    fvm_net_close(application);
    FVM_PortSocket *received = fvm_port_tcp_accept(listener, 1);
    check(peer.served && fallback.served == supplemental && connected == success && (received != 0) == success,
        "enforce master permissions before any application or unauthorized supplemental connection");
    if (received)
    {
        fvm_port_socket_close(received);
    }
    fvm_port_socket_close(listener);
    fvm_port_socket_close(master);
}

}


/* EN: Run raw and XML loopback scenarios. / RU: Выполнить оба сценария loopback. */
int main()
{
    FVM_Runtime *vm = runtime();
    exchange(vm, false);
    exchange(vm, true);
    const char valid[] = "<?xml version='1.0' encoding='UTF-8'?><!DOCTYPE cross-domain-policy SYSTEM 'policy.dtd'>"
        "<cross-domain-policy><!-- origins --><allow-access-from domain='*.EXAMPLE' to-ports='1-5, %u'/></cross-domain-policy>";
    const char secure[] = "<cross-domain-policy><allow-access-from domain='source.example' secure='true'"
        " to-ports='%u'></allow-access-from></cross-domain-policy>";
    const char wrong[] = "<cross-domain-policy><allow-access-from domain='other.example' to-ports='%u'/></cross-domain-policy>";
    const char malformed[] = "<cross-domain-policy><allow-access-from domain='*' to-ports='%u'/>"
        "<allow-access-from domain='*' to-ports='20-10'/></cross-domain-policy>";
    policy_exchange(vm, valid, "127.0.0.1", "http://source.example/movie.swf", false, true, true);
    policy_exchange(vm, valid, "127.0.0.1", "http://example/movie.swf", false, true, true);
    policy_exchange(vm, secure, "127.0.0.1", "https://source.example/movie.swf", false, true, true);
    policy_exchange(vm, secure, "127.0.0.1", "http://source.example/movie.swf", false, true, false);
    policy_exchange(vm, wrong, "127.0.0.1", "http://source.example/movie.swf", false, true, false);
    policy_exchange(vm, malformed, "127.0.0.1", "http://source.example/movie.swf", false, true, false);
    policy_exchange(vm, valid, "localhost", "http://source.example/movie.swf", false, false, false);
    policy_exchange(vm, valid, "127.0.0.1", "http://source.example/movie.swf", true, false, false);
    policy_exchange(vm, valid, "127.0.0.1", "http://source.example/movie.swf", false, true, true, 9);
    policy_exchange(vm, valid, "127.0.0.1", "http://source.example/movie.swf", true, false, false, 9);
    policy_exchange(vm, valid, "127.0.0.1", "local.swf", false, false, false);
    automatic_exchange(vm, false, valid, true);
    automatic_exchange(vm, true, valid, true);
    automatic_exchange(vm, true,
        "<cross-domain-policy><site-control permitted-cross-domain-policies='none'/>"
        "<allow-access-from domain='*' to-ports='%u'/></cross-domain-policy>", false);
    automatic_exchange(vm, true,
        "<cross-domain-policy><site-control permitted-cross-domain-policies='master-only'/>"
        "<allow-access-from domain='other.example' to-ports='%u'/></cross-domain-policy>", false);
    master_exchange("master-only", true, false);
    master_exchange("master-only", false, false);
    master_exchange("none", true, false);
    master_exchange("all", false, true);
    fvm_runtime_destroy(vm);
    return EXIT_SUCCESS;
}
