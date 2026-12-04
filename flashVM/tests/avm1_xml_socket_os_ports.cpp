/* Copyright (c) 2026 bhgv
 * EN: Exercise XMLSocket framing, idle callbacks and local close with a real loopback peer.
 * RU: Проверить кадрирование XMLSocket, события в простое и закрытие с узлом loopback.
 */
#include "avm1_connection_fixture.hpp"
#include "network_port.h"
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
}


/* EN: Run raw and XML loopback scenarios. / RU: Выполнить оба сценария loopback. */
int main()
{
    FVM_Runtime *vm = runtime();
    exchange(vm, false);
    exchange(vm, true);
    fvm_runtime_destroy(vm);
    return EXIT_SUCCESS;
}
