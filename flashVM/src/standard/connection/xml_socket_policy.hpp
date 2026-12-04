/* Copyright (c) 2026 bhgv
 * EN: Bound explicit ActionScript socket policy registrations and worker inputs.
 * RU: Ограничения явных регистраций политики сокетов ActionScript и входных данных потока.
 */
#ifndef FVM_XML_SOCKET_POLICY_HPP
#define FVM_XML_SOCKET_POLICY_HPP /* Private XMLSocket policy contract. */
#include "network/socket.h"

#define FVM_XML_SOCKET_HOST_BYTES 254U    /* Maximum normalized hostname plus terminator. */
#define FVM_XML_SOCKET_FIRST_PORT 1024U   /* Restrict policy and destination ports to unprivileged services. */
#define FVM_XML_SOCKET_LAST_PORT 65535U   /* Largest TCP port. */
#define FVM_XML_SOCKET_POLICY_PROBES 4U   /* Maximum explicit endpoints tried per connection. */
#define FVM_XML_SOCKET_POLICY_SLOTS 32U   /* Maximum distinct registrations per context. */
#define FVM_XML_SOCKET_POLICY_BYTES 16384U /* Maximum policy document size including its framing NUL. */
#define FVM_XML_SOCKET_POLICY_MS 3000UL    /* Shared deadline for all policy probes in one worker. */
#define FVM_XML_SOCKET_POLICY_VERSION 0x0100U /* Hide loadPolicyFile before SWF7. */

struct FVM_Context;

/* EN: Copy relevant policy ports and requester identity into a worker job.
 * RU: Скопировать подходящие порты политики и данные происхождения в рабочую задачу. */
struct FVM_XmlSocketPolicyProbe
{
    unsigned int ports[FVM_XML_SOCKET_POLICY_PROBES]; /* Registered policy ports on the destination host. */
    unsigned int count;                              /* Number of copied ports. */
    char source[FVM_XML_SOCKET_HOST_BYTES];            /* Canonical HTTP(S) source hostname. */
    bool secure;                                      /* Source is an HTTPS movie. */
};

namespace fvm_connections
{
struct Origin;

/* EN: Copy registrations on host for source without retaining owner state.
 * RU: Скопировать регистрации host для source без удержания состояния владельца. */
FVM_XmlSocketPolicyProbe xml_socket_policy_probes(FVM_Context *, const Origin &, const char *host);

/* EN: Release registrations owned by context without waiting for workers.
 * RU: Освободить регистрации context без ожидания рабочих потоков. */
void close_xml_socket_policies(FVM_Context *);
}

#ifdef OS_PORTS
/* EN: Validate a complete borrowed policy document for the copied source and port.
 * Return false for unsupported syntax, malformed input or missing permission.
 * RU: Проверить полный заимствованный документ политики для скопированных источника
 * и порта. Вернуть false при неподдерживаемом синтаксисе, ошибке или отсутствии допуска. */
bool fvm_xml_socket_policy_allows(const char *, size_t, const FVM_XmlSocketPolicyProbe &, unsigned int port);

/* EN: Probe one exact host and open its authorized numeric peer. Return an owned
 * application socket or null. Run only on a native worker with borrowed control.
 * RU: Проверить политику точного узла и открыть разрешённый числовой адрес.
 * Вернуть сокет во владение либо null. Вызывать в рабочем потоке с заимствованным control. */
FVM_NetSocket *fvm_xml_socket_policy_open(const char *host, const char *port_text, unsigned int port,
    const FVM_XmlSocketPolicyProbe &, const FVM_NetControl *);
#endif
#endif
