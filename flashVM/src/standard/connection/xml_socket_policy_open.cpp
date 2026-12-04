/* Copyright (c) 2026 bhgv
 * EN: Fetch registered socket policy documents and pin an authorized connection to the supplying peer.
 * RU: Получение зарегистрированной политики и привязка разрешённого соединения к ответившему адресу.
 */
#ifdef OS_PORTS
#include "xml_socket_policy.hpp"
#include "monotonic_port.h"
#include <cstdio>
#include <cstring>

namespace
{

/* EN: Close a native policy socket on any exit. / RU: Закрыть сокет политики при любом выходе. */
struct ProbeSocket
{
    FVM_NetSocket *handle; /* Owned until this scope leaves. */

    explicit ProbeSocket(FVM_NetSocket *socket) : handle(socket) {}
    ~ProbeSocket() { fvm_net_close(handle); }

  private:
    ProbeSocket(const ProbeSocket &); /* Socket ownership cannot be copied. */
    ProbeSocket &operator=(const ProbeSocket &); /* Socket ownership cannot be assigned. */
};


/* EN: Read the remaining whole millisecond budget, or zero when expired.
 * RU: Получить оставшийся бюджет целых миллисекунд либо ноль по окончании срока. */
unsigned long remaining(double end)
{
    double now = 0;
    return fvm_port_monotonic_ms(&now) && now < end ? static_cast<unsigned long>(end - now) : 0;
}


/* EN: Send the fixed NUL-framed policy request, and read one bounded nonempty document.
 * Return the connected peer's numeric address only if the entire policy admits the caller.
 * RU: Отправить фиксированный запрос политики с NUL, прочитать один ограниченный документ.
 * Вернуть числовой адрес собеседника только при допуске по полному документу. */
bool probe(const char *host, unsigned int endpoint, unsigned int port, const FVM_XmlSocketPolicyProbe &request,
    unsigned long ms, const FVM_NetControl *control, char peer[FVM_NET_PEER_HOST_BYTES])
{
    static const char query[] = "<policy-file-request />"; /* Wire request includes the NUL terminator. */
    char service[6]; /* Five decimal port digits plus terminator. */
    std::sprintf(service, "%u", endpoint);
    ProbeSocket socket(fvm_net_open_controlled(host, service, ms, ms, control));
    if (!socket.handle)
    {
        return false;
    }
    for (size_t sent = 0; sent < sizeof(query);)
    {
        size_t count = 0;
        if (!fvm_net_write(socket.handle, query + sent, sizeof(query) - sent, &count) || !count)
        {
            return false;
        }
        sent += count;
    }
    char document[FVM_XML_SOCKET_POLICY_BYTES];
    for (size_t used = 0; used < sizeof(document);)
    {
        size_t count = 0;
        if (!fvm_net_read(socket.handle, document + used, sizeof(document) - used, &count) || !count)
        {
            return false;
        }
        const char *end = static_cast<const char *>(std::memchr(document + used, 0, count));
        if (end)
        {
            return fvm_xml_socket_policy_allows(document, static_cast<size_t>(end - document), request, port) &&
                fvm_net_peer_host(socket.handle, peer);
        }
        used += count;
    }
    return false;
}
}


/* EN/RU: See xml_socket_policy.hpp. / См. xml_socket_policy.hpp. */
FVM_NetSocket *fvm_xml_socket_policy_open(const char *host, const char *port_text, unsigned int port,
    const FVM_XmlSocketPolicyProbe &request, const FVM_NetControl *control)
{
    double start = 0;
    if (!fvm_port_monotonic_ms(&start))
    {
        return 0;
    }
    const double end = start + FVM_XML_SOCKET_POLICY_MS;
    for (unsigned int i = 0; i < request.count; ++i)
    {
        const unsigned long time = remaining(end);
        if (!time)
        {
            break;
        }
        char peer[FVM_NET_PEER_HOST_BYTES];
        if (probe(host, request.ports[i], port, request, time, control, peer))
        {
            return fvm_net_open_numeric(peer, port_text, FVM_NET_CONNECT_MS, control);
        }
    }
    return 0;
}
#endif
