/* Copyright (c) 2026 bhgv
 * EN: Connect to an authorized numeric peer and inspect its address.
 * RU: Подключение к разрешённому числовому узлу и чтение его адреса.
 */

/* EN/RU: See socket.h. / См. socket.h. */
FVM_NetSocket *fvm_net_open_numeric(const char *host, const char *port, unsigned long ms, const FVM_NetControl *control)
{
    return fvm_net_open_numeric_controlled(host, port, ms, ms, control);
}


/* EN/RU: See socket.h. / См. socket.h. */
FVM_NetSocket *fvm_net_open_numeric_controlled(const char *host, const char *port, unsigned long connect_ms,
    unsigned long total_ms, const FVM_NetControl *control)
{
    return net_open_controlled(host, port, connect_ms, total_ms, control, AI_NUMERICHOST | AI_NUMERICSERV);
}

/* EN/RU: See socket.h. / См. socket.h. */
int fvm_net_peer_host(FVM_NetSocket *s, char out[FVM_NET_PEER_HOST_BYTES])
{
    struct sockaddr_storage address;
#ifdef _WIN32
    int size = sizeof(address);
#else
    socklen_t size = sizeof(address);
#endif
    return s && out && !getpeername(s->handle, (struct sockaddr *)&address, &size) &&
        !getnameinfo((struct sockaddr *)&address, size, out, FVM_NET_PEER_HOST_BYTES, 0, 0, NI_NUMERICHOST);
}
