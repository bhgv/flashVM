/* Copyright (c) 2026 bhgv
 * EN: Route copied LocalConnection arguments between Linux process owners.
 * RU: Доставлять копии аргументов LocalConnection между владельцами в Linux.
 */
#include "local_connection.hpp"
#include "../../avm1/scope_keywords.hpp"
#include "flashvm/avm1_connections.h"
#include "monotonic_port.h"
#include <cstring>

namespace fvm_local
{

/* EN: Start without a socket. / RU: Начать без сокета. */
Endpoint::Endpoint() : fd(FVM_LOCAL_IPC_CLOSED), expires(0)
{
}


/* EN: Release the descriptor when its owner leaves. / RU: Освободить дескриптор при уходе владельца. */
Endpoint::~Endpoint()
{
    reset();
}


/* EN: Close this socket and clear its deadline. / RU: Закрыть сокет и сбросить срок ожидания. */
void Endpoint::reset()
{
#if defined(LINUX) && defined(OS_PORTS)
    if (fd >= 0)
    {
        fvm_port_local_ipc_close(fd);
    }
#endif
    fd = FVM_LOCAL_IPC_CLOSED;
    expires = 0;
}


/* EN: Adopt source's descriptor and make source empty.
 * RU: Принять дескриптор source и опустошить source. */
void Endpoint::transfer(Endpoint &source)
{
    reset();
    fd = source.fd;
    expires = source.expires;
    source.fd = FVM_LOCAL_IPC_CLOSED;
    source.expires = 0;
}
}

#if defined(LINUX) && defined(OS_PORTS)
namespace
{
using namespace fvm_local;

const double wait_ms = 3000;              /* Maximum wait for a request or receipt. */
const size_t header_size = 10;             /* Version, flags and four little-endian lengths. */
const size_t max_packet = max_message_bytes + header_size; /* Payload plus framing. */
const unsigned char flag_remote = 1;      /* Source used HTTP or HTTPS. */
const unsigned char flag_secure = 2;      /* Source used HTTPS. */
const unsigned char admitted = 1;         /* Positive receiver receipt. */
const unsigned char denied = 0;           /* Negative receiver receipt. */
const unsigned int per_turn = 8;          /* Maximum callbacks in each IPC direction per poll. */


/* EN: Mix a counted name into the same case-insensitive route namespace.
 * RU: Получить одинаковый ключ для имён маршрута, различающихся регистром. */
void make_key(const Name &name, unsigned char *key)
{
    const unsigned long seeds[] = {2166136261UL, 2246822519UL}; /* Independent address fingerprints. */
    const unsigned long boundary = 0x10000UL + name.domain.size(); /* Outside the UTF-16 alphabet. */
    for (unsigned int part = 0; part < 2; ++part)
    {
        const unsigned long domain = fvm_avm1_folded_name_hash(name.domain, seeds[part]);
        const unsigned long scope = ((domain ^ boundary) * 16777619UL) & 0xffffffffUL;
        const unsigned long route = fvm_avm1_folded_name_hash(name.channel, scope);
        for (unsigned int byte = 0; byte < 4; ++byte)
        {
            key[part * 4 + byte] = static_cast<unsigned char>(route >> (byte * 8));
        }
    }
}


/* EN: Read the monotonic deadline for a new exchange, or zero on clock failure.
 * RU: Получить монотонный срок нового обмена либо ноль при отказе часов. */
double deadline()
{
    double now = 0;
    return fvm_port_monotonic_ms(&now) ? now + wait_ms : 0;
}


/* EN: Check whether an endpoint can still wait. / RU: Проверить, может ли сокет ещё ожидать. */
bool expired(const Endpoint &socket)
{
    double now = 0;
    return !fvm_port_monotonic_ms(&now) || now >= socket.expires;
}


/* EN: Encode one copied request into a borrowed packet buffer and return its size.
 * RU: Записать скопированный запрос в заимствованный буфер и вернуть его размер. */
size_t encode(const Message &message, unsigned char *wire)
{
    const fvm_detail::string *const fields[] = {
        &message.destination.domain, &message.destination.channel, &message.method, &message.source_domain};
    wire[0] = static_cast<unsigned char>(message.source_version);
    wire[1] = (message.source_remote ? flag_remote : 0) | (message.source_secure ? flag_secure : 0);
    size_t cursor = header_size;
    for (unsigned int i = 0; i < 4; ++i)
    {
        const size_t size = fields[i]->size();
        wire[2 + i * 2] = static_cast<unsigned char>(size);
        wire[3 + i * 2] = static_cast<unsigned char>(size >> 8);
        std::memcpy(wire + cursor, fields[i]->data(), size);
        cursor += size;
    }
    std::memcpy(wire + cursor, message.bytes.begin(), message.bytes.size());
    return cursor + message.bytes.size();
}


/* EN: Validate a packet and require its full route to match the listener.
 * RU: Проверить пакет и полное совпадение маршрута с именем слушателя. */
bool decode(const unsigned char *wire, size_t count, const Name &name, Message &message)
{
    if (count < header_size || wire[0] < FVM_SWF_VERSION_6 || wire[0] > FVM_SWF_AVM1_PLAYBACK_MAX_VERSION ||
        wire[1] > (flag_remote | flag_secure) || wire[1] == flag_secure)
    {
        return false;
    }
    message.source_version = wire[0];
    message.source_remote = (wire[1] & flag_remote) != 0;
    message.source_secure = (wire[1] & flag_secure) != 0;
    fvm_detail::string *const fields[] = {
        &message.destination.domain, &message.destination.channel, &message.method, &message.source_domain};
    size_t cursor = header_size;
    for (unsigned int i = 0; i < 4; ++i)
    {
        const size_t size = wire[2 + i * 2] + (static_cast<size_t>(wire[3 + i * 2]) << 8);
        if ((!size && i) || size > max_name_bytes || size > count - cursor || std::memchr(wire + cursor, 0, size))
        {
            return false;
        }
        *fields[i] = fvm_detail::string(reinterpret_cast<const char *>(wire + cursor), size);
        cursor += size;
    }
    if (message.destination.domain != name.domain ||
        !fvm_avm1_folded_name_equal(message.destination.channel, name.channel) ||
        reserved_method(message.method) ||
        fvm_connections::hostname(message.source_domain.data(), message.source_domain.size()) != message.source_domain ||
        (!message.source_remote && message.source_domain != "localhost"))
    {
        return false;
    }
    message.bytes.assign(wire + cursor, wire + count);
    return true;
}


/* EN: Queue a whole request without entering ActionScript or keeping a borrowed binding.
 * RU: Поставить целый запрос в очередь без вызовов ActionScript и заимствованной привязки. */
FVM_Result read_request(Binding &binding, Queue &accepted)
{
    Endpoint &peer = binding.accepted;
    if (peer.fd < 0)
    {
        peer.fd = fvm_port_local_ipc_accept(binding.listener.fd);
        if (peer.fd < 0)
        {
            return FVM_OK;
        }
        peer.expires = deadline();
    }
    unsigned char wire[max_packet];
    size_t size = 0;
    const int status = fvm_port_local_ipc_receive(peer.fd, wire, sizeof(wire), &size);
    if (status == FVM_LOCAL_IPC_AGAIN && !expired(peer))
    {
        return FVM_OK;
    }
    Endpoint socket;
    socket.transfer(peer);
    if (status != FVM_LOCAL_IPC_READY)
    {
        return FVM_OK;
    }
    Message *message = new Message;
    try
    {
        if (decode(wire, size, binding.name, *message))
        {
            message->ipc.transfer(socket);
            message->route_id = binding.route_id;
            accepted.push(message);
            return FVM_OK;
        }
    }
    catch (const std::bad_alloc &)
    {
        delete message;
        return FVM_OUT_OF_MEMORY;
    }
    delete message;
    fvm_port_local_ipc_send(socket.fd, &denied, sizeof(denied));
    return FVM_OK;
}
}
#endif

namespace fvm_local
{

/* EN/RU: See local_ipc.hpp. / См. local_ipc.hpp. */
bool ipc_listen(Endpoint &socket, const Name &name)
{
#if defined(LINUX) && defined(OS_PORTS)
    unsigned char key[FVM_LOCAL_IPC_KEY_BYTES];
    make_key(name, key);
    socket.fd = fvm_port_local_ipc_listen(key);
    return socket.fd >= 0;
#else
    (void)socket;
    (void)name;
    return false;
#endif
}


/* EN/RU: See local_ipc.hpp. / См. local_ipc.hpp. */
void ipc_connect(Message &message)
{
#if defined(LINUX) && defined(OS_PORTS)
    unsigned char key[FVM_LOCAL_IPC_KEY_BYTES];
    make_key(message.destination, key);
    message.ipc.fd = fvm_port_local_ipc_open(key);
    message.ipc.expires = deadline();
#else
    (void)message;
#endif
}


/* EN/RU: See local_ipc.hpp. / См. local_ipc.hpp. */
bool ipc_post(FVM_LocalConnectionState *owner, Message *message)
{
#if defined(LINUX) && defined(OS_PORTS)
    if (message->ipc.fd >= 0 && !expired(message->ipc))
    {
        unsigned char wire[max_packet];
        const size_t size = encode(*message, wire);
        if (fvm_port_local_ipc_send(message->ipc.fd, wire, size) == FVM_LOCAL_IPC_READY)
        {
            owner->ipc_sent.push(message);
            return true;
        }
    }
#else
    (void)owner;
    (void)message;
#endif
    return false;
}


/* [GC:] EN/RU: See local_ipc.hpp. / См. local_ipc.hpp. */
FVM_Result ipc_poll(FVM_Context *context, FVM_LocalConnectionState *owner)
{
#if defined(LINUX) && defined(OS_PORTS)
    FVM_Result result = FVM_OK;
    const unsigned int count = owner->ipc_sent.count;
    unsigned int completed = 0;
    for (unsigned int i = 0; i < count && completed < per_turn && result == FVM_OK; ++i)
    {
        Message *message = owner->ipc_sent.pop();
        unsigned char receipt = 0;
        size_t size = 0;
        const int status = fvm_port_local_ipc_receive(message->ipc.fd, &receipt, sizeof(receipt), &size);
        if (status == FVM_LOCAL_IPC_AGAIN && !expired(message->ipc))
        {
            owner->ipc_sent.push(message);
            continue;
        }
        const bool ok = status == FVM_LOCAL_IPC_READY && receipt == admitted;
        FVM_Object *sender = finish(context, owner, message->ticket);
        delete message;
        ++completed;
        result = notify(context, sender, ok);
    }
    Queue requests;
    Binding *start = owner->bindings;
    if (owner->ipc_cursor)
    {
        while (start && start->route_id >= owner->ipc_cursor)
        {
            start = start->next;
        }
    }
    if (!start)
    {
        start = owner->bindings;
    }
    for (Binding *binding = start; binding && requests.count < per_turn && result == FVM_OK;)
    {
        if (binding->listener.fd >= 0)
        {
            result = read_request(*binding, requests);
        }
        owner->ipc_cursor = binding->route_id;
        binding = binding->next ? binding->next : owner->bindings;
        if (binding == start)
        {
            break;
        }
    }
    while (requests.head && result == FVM_OK)
    {
        Message *message = requests.pop();
        Endpoint socket;
        socket.transfer(message->ipc);
        Queue current;
        current.push(message);
        Binding *binding = receiver(owner, message->destination);
        bool delivered = false;
        if (binding && binding->route_id == message->route_id)
        {
            result = deliver(context, binding, *message, delivered);
        }
        const unsigned char receipt = delivered && result == FVM_OK ? admitted : denied;
        fvm_port_local_ipc_send(socket.fd, &receipt, sizeof(receipt));
    }
    return result;
#else
    (void)context;
    (void)owner;
    return FVM_UNSUPPORTED;
#endif
}
}


/* EN/RU: See avm1_connections.h. / См. avm1_connections.h. */
extern "C" FVM_Result fvm_avm1_enable_local_connection_ipc(FVM_Context *context)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
#if defined(LINUX) && defined(OS_PORTS)
    if (context->local_connection_ipc)
    {
        return FVM_OK;
    }
    if (context->local_connections && (context->local_connections->bindings || context->local_connections->pending))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!fvm_port_local_ipc_available())
    {
        return FVM_UNSUPPORTED;
    }
    context->local_connection_ipc = true;
    return FVM_OK;
#else
    return FVM_UNSUPPORTED;
#endif
}
