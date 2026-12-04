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

/* EN: Distinguish an unavailable listener from one sending an invalid policy.
 * RU: Отличать недоступный адрес от узла, выдавшего некорректную политику. */
enum ProbeResult
{
    absent,   /* TCP did not connect. */
    rejected, /* TCP connected but no complete valid policy was supplied. */
    valid     /* A complete policy was parsed. */
};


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


/* EN: Read the policy on endpoint and return the actual peer, meta-policy and
 * access decision. A nonnull numeric address bypasses DNS when the master
 * has already selected a peer. control and all inputs are borrowed.
 * RU: Прочитать политику на endpoint и вернуть адрес узла, метаполитику и допуск.
 * При наличии адреса numeric DNS пропускается, так как узел уже выбран.
 * control и входные данные заимствуются. */
ProbeResult probe(const char *host, const char *numeric, unsigned int endpoint, unsigned int port,
    const FVM_XmlSocketPolicyProbe &request, unsigned long ms, const FVM_NetControl *control,
    char peer[FVM_NET_PEER_HOST_BYTES], unsigned int &mode, int &allowed)
{
    static const char query[] = "<policy-file-request />"; /* Wire request includes the NUL terminator. */
    char service[6]; /* Five decimal port digits plus terminator. */
    std::sprintf(service, "%u", endpoint);
    ProbeSocket socket(numeric ? fvm_net_open_numeric(numeric, service, ms, control) :
        fvm_net_open_controlled(host, service, ms, ms, control));
    if (!socket.handle)
    {
        return absent;
    }
    for (size_t sent = 0; sent < sizeof(query);)
    {
        size_t count = 0;
        if (!fvm_net_write(socket.handle, query + sent, sizeof(query) - sent, &count) || !count)
        {
            return rejected;
        }
        sent += count;
    }
    char document[FVM_CROSS_DOMAIN_POLICY_BYTES + 1U];
    for (size_t used = 0; used < sizeof(document);)
    {
        size_t count = 0;
        if (!fvm_net_read(socket.handle, document + used, sizeof(document) - used, &count) || !count)
        {
            return rejected;
        }
        const char *end = static_cast<const char *>(std::memchr(document + used, 0, count));
        if (end)
        {
            const FVM_CrossDomainRequest query_policy = {request.source, port, request.secure, 0, {0}, 0};
            mode = fvm_cross_domain_policy_evaluate(document, static_cast<size_t>(end - document), &query_policy, &allowed);
            return mode && fvm_net_peer_host(socket.handle, peer) ? valid : rejected;
        }
        used += count;
    }
    return rejected;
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
    unsigned int mode = FVM_CROSS_DOMAIN_INVALID;
    int allowed = 0;
    char master_peer[FVM_NET_PEER_HOST_BYTES];
    const ProbeResult master = probe(host, 0, request.master_port, port, request,
        FVM_XML_SOCKET_POLICY_MASTER_MS, control, master_peer, mode, allowed);
    if (master == rejected || (master == valid && mode == FVM_CROSS_DOMAIN_NONE))
    {
        return 0;
    }
    if (master == valid && allowed)
    {
        return fvm_net_open_numeric(master_peer, port_text, FVM_NET_CONNECT_MS, control);
    }
    if (master == valid && mode != FVM_CROSS_DOMAIN_ALL)
    {
        return 0;
    }
    const char *numeric = master == valid ? master_peer : 0;
    for (unsigned int i = 0; i <= request.count; ++i)
    {
        const unsigned int endpoint = i < request.count ? request.ports[i] : port;
        if (i < request.count && endpoint == port)
        {
            continue; /* The destination port is reserved for the final probe. */
        }
        const unsigned long time = remaining(end) / (request.count - i + 1U);
        if (!time)
        {
            break;
        }
        char peer[FVM_NET_PEER_HOST_BYTES];
        if (probe(host, numeric, endpoint, port, request, time, control, peer, mode, allowed) == valid && allowed)
        {
            return fvm_net_open_numeric(peer, port_text, FVM_NET_CONNECT_MS, control);
        }
    }
    return 0;
}
#endif
