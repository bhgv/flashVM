/* Copyright (c) 2026 bhgv
 * EN: Native paired player launch connection helpers.
 * RU: Вспомогательные функции соединения при запуске парного плеера.
 */

/* EN: Parse an inherited, connected stream descriptor without opening a listener or path.
 * RU: Разобрать унаследованный связанный поток без открытия слушателя или файла. */
static int connected(const char *value)
{
    struct sockaddr_storage peer;
    socklen_t size = sizeof(peer), type_size = sizeof(int);
    char *end;
    int type;
    long fd = strtol(value, &end, 10);
    if (!*value || *end || fd < PLAYER_MIN_FD || fd > INT_MAX ||
        getsockopt((int)fd, SOL_SOCKET, SO_TYPE, &type, &type_size) ||
        type != SOCK_STREAM || getpeername((int)fd, (struct sockaddr *)&peer, &size))
    {
        return -1;
    }
    return (int)fd;
}


/* EN: Open the explicit TCP address. Announce a listening port before accepting
 * one peer. Return an owned stream or -1 on failure.
 * RU: Открыть указанный TCP-адрес. Объявить порт до приёма одного соединения.
 * Вернуть свой поток или -1 при ошибке. */
static int open_tcp(const char *host, const char *port, int listen_once)
{
    unsigned actual;
    int listener;
    int fd = -1;
    if (!listen_once)
    {
        return phytcpdial(host, port, PLAYER_TCP_DIAL_MS);
    }
    listener = phytcplisten(host, port, &actual);
    if (listener >= 0)
    {
        if (printf("styx listening %u\n", actual) >= 0 && !fflush(stdout))
        {
            fd = phytcpaccept(listener);
        }
        close(listener);
    }
    return fd;
}
