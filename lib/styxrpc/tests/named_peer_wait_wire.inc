/* Copyright (c) 2026 bhgv
 * EN: Observe a parked original Tread, a neighboring request, and exact flush.
 * RU: Проверить отложенный Tread, соседний запрос и точную отмену flush.
 */


/* EN: Send one real 9P request over the test's borrowed blocking socket.
 * RU: Отправить один настоящий запрос 9P через заимствованный сокет теста. */
static int send_call(int fd, Fcall request)
{
    uchar frame[TEST_MSIZE];
    unsigned size = convS2M(&request, frame, sizeof(frame));
    return size && send(fd, frame, size, MSG_NOSIGNAL) == (ssize_t)size;
}


/* EN: Read the next reply and keep the data fields borrowed from storage.
 * RU: Прочитать следующий ответ. Поля данных заимствуются из storage. */
static int read_call(int fd, uchar storage[TEST_MSIZE], Fcall *reply, unsigned type, unsigned tag)
{
    if (recv(fd, storage, 4, MSG_WAITALL) != 4)
    {
        return 0;
    }
    unsigned size = GBIT32(storage);
    return size >= 7 && size <= TEST_MSIZE &&
        recv(fd, storage + 4, size - 4, MSG_WAITALL) == (ssize_t)(size - 4) &&
        convM2S(storage, size, reply) == size && reply->type == type && reply->tag == tag;
}


/* EN: Require one known acknowledgement. This helper retains no reply views.
 * RU: Проверить конкретное подтверждение, не удерживая поля ответа. */
static int call(int fd, Fcall request, unsigned reply_type)
{
    uchar storage[TEST_MSIZE];
    Fcall reply;
    return send_call(fd, request) && read_call(fd, storage, &reply, reply_type, request.tag);
}


/* EN: Enroll raw fid 2 at /deferred-wire, leaving fid 1 for the ordering barrier.
 * RU: Подключить fid 2 к /deferred-wire. Fid 1 останется для проверки порядка. */
static int open_wire_port(int fd)
{
    char enroll[] = {STYXRPC_NAMED_OPEN_SRECORD, 0, 0, 0, 15, 0,
        '/', 'd', 'e', 'f', 'e', 'r', 'r', 'e', 'd', '-', 'w', 'i', 'r', 'e'};
    return call(fd, (Fcall){.type = Tversion, .tag = NOTAG, .msize = TEST_MSIZE, .version = "9P2000"}, Rversion) &&
        call(fd, (Fcall){.type = Tattach, .tag = 1, .fid = 1, .afid = NOFID, .uname = "fixture", .aname = ""}, Rattach) &&
        call(fd, (Fcall){.type = Twalk, .tag = 2, .fid = 1, .newfid = 2, .nwname = 1,
            .wname = {STYXRPC_NAMED_SERVICE}}, Rwalk) &&
        call(fd, (Fcall){.type = Topen, .tag = 3, .fid = 2, .mode = ORDWR}, Ropen) &&
        call(fd, (Fcall){.type = Twrite, .tag = 4, .fid = 2, .count = sizeof(enroll), .data = enroll}, Rwrite);
}


/* EN: Require the stat reply before the read reply, while no writer exists.
 * RU: Получить stat раньше ответа чтения, пока писателя ещё нет. */
static int park_wire_read(int fd, unsigned tag)
{
    char command[] = {STYXRPC_NAMED_READ, 0, 0, 0, 0};
    return call(fd, (Fcall){.type = Twrite, .tag = tag - 1, .fid = 2, .count = sizeof(command),
            .data = command}, Rwrite) &&
        send_call(fd, (Fcall){.type = Tread, .tag = tag, .fid = 2, .count = STYXRPC_NAMED_REPLY}) &&
        call(fd, (Fcall){.type = Tstat, .tag = tag + 1, .fid = 1}, Rstat);
}


/* EN: Match the first waiting read, then flush a second without closing its fid.
 * RU: Сопоставить первое ожидание, затем отменить второе без закрытия fid. */
static int check_wire_wait(StyxRpcNamedRegistry *registry, StyxClient *local, int fd)
{
    unsigned char wire[FVM_SUNIFIED_OVERHEAD + 1U];
    const unsigned char value = 1;
    size_t size;
    if (!local || !open_wire_port(fd) || !park_wire_read(fd, 6) ||
        fvm_sunified_write(STYXRPC_NAMED_BOOLEAN, &value, 1, wire, sizeof(wire), &size) != FVM_S_OK)
    {
        return 0;
    }
    StyxRpcVfsFile *writer = styxrpc_named_open(local, "/deferred-wire");
    int ok = writer && styxrpc_named_send(writer, wire, size) == STYXRPC_IO_OK;
    styxrpc_vfs_close(writer, 0);
    uchar storage[TEST_MSIZE];
    Fcall reply;
    unsigned char header[STYXRPC_NAMED_REPLY] = {0, 0, 0, (unsigned char)size};
    StyxRpcNamedDiagnostics stats;
    return ok && read_call(fd, storage, &reply, Rread, 6) && reply.count == sizeof(header) &&
        !memcmp(reply.data, header, sizeof(header)) &&
        send_call(fd, (Fcall){.type = Tread, .tag = 8, .fid = 2, .offset = sizeof(header), .count = size}) &&
        read_call(fd, storage, &reply, Rread, 8) && reply.count == size && !memcmp(reply.data, wire, size) &&
        park_wire_read(fd, 10) && call(fd, (Fcall){.type = Tflush, .tag = 12, .oldtag = 10}, Rflush) &&
        styxrpc_named_diagnostics_read(registry, &stats) && stats.waiting_receivers == 0 &&
        call(fd, (Fcall){.type = Tstat, .tag = 13, .fid = 1}, Rstat);
}


/* EN: Host an independent raw stream and release both sides on every result.
 * RU: Запустить независимый поток 9P и закрыть обе стороны при любом исходе. */
static int wire_wait(StyxRpcNamedRegistry *registry)
{
    int fds[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds))
    {
        return 0;
    }
    const struct timeval timeout = {.tv_sec = 2};
    if (setsockopt(fds[1], SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)))
    {
        close(fds[0]);
        close(fds[1]);
        return 0;
    }
    StyxRpcNamedPeer *peer = styxrpc_named_peer_host(phyposixfd(fds[0], TEST_STREAM), registry,
        TEST_MSIZE, TEST_WAIT_MS, 1);
    int ok = check_wire_wait(registry, styxrpc_named_peer_client(peer), fds[1]);
    close(fds[1]);
    styxrpc_named_peer_destroy(peer);
    if (!ok)
    {
        fprintf(stderr, "named Tread did not wait for readiness or retire on flush\n");
    }
    return ok;
}
