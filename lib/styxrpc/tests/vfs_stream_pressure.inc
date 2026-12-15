/* Copyright (c) 2026 bhgv
 * EN: Check tag capacity and cancellation before the first wire byte.
 * RU: Проверить ёмкость тегов и отмену до первого байта протокола.
 */
typedef struct Admission
{
    StyxClient *session; /* Borrowed session, observed by the wait hook. */
    Peer *peer;          /* Borrowed provider fixture with the release gate. */
    unsigned polls;     /* Number of calls on this synchronous requester. */
    int valid;          /* The first-tag wait must observe the occupied tag. */
} Admission;


/* EN: After the preflight poll, inspect the shared client while its one
 * tag is still busy. Allow the peer to release it or cancel before admission.
 * RU: После предварительного опроса проверить общий клиент, пока его тег
 * занят. Разрешить провайдеру освободить тег либо отменить до допуска. */
static int on_capacity(void *opaque)
{
    Admission *admission = opaque;
    if (++admission->polls != 2U)
    {
        return 0;
    }
    unsigned occupied, capacity;
    const int pinned = styxclientretain(admission->session);
    admission->valid = pinned &&
        styxclienttagcounts(admission->session, &occupied, &capacity) &&
        capacity == 1 && occupied == 1;
    if (pinned)
    {
        styxclientfree(admission->session);
    }
    if (admission->peer->scenario == CancelWriteTag)
    {
        return 1;
    }
    __atomic_store_n(&admission->peer->released, 1, __ATOMIC_RELEASE);
    return 0;
}


/* EN: Exhaust tag capacity with stream's read; test a separate fid before its
 * first wire request. Confirm a cancelled write leaves that fid usable.
 * RU: Занять тег чтением stream и проверить другой fid до его первого
 * запроса. Убедиться, что отменённая до допуска запись не испортила fid. */
static int check_capacity(StyxClient *session, StyxRpcVfsStream *stream,
    StyxRpcVfsFile *control, Peer *peer)
{
    char bytes[READ_UNIT];
    size_t used = 0;
    if (!open_ready(stream, peer) ||
        styxrpc_vfs_stream_read(stream, 0, bytes, sizeof(bytes), &used) != STYXRPC_STREAM_PENDING ||
        !await(&peer->held))
    {
        return 0;
    }
    Admission admission = {.session = session, .peer = peer};
    int passed;
    if (peer->scenario == WaitStatTag)
    {
        StyxRpcFileInfo info;
        passed = styxrpc_vfs_file_stat_until(control, &info, on_capacity, &admission) == STYXRPC_IO_OK &&
            info.length == FILE_BYTES;
    }
    else
    {
        const StyxRpcIoOutcome status = styxrpc_vfs_file_write_until(control, 0, "w", 1, &used, on_capacity, &admission);
        passed = peer->scenario == WaitWriteTag ? status == STYXRPC_IO_OK && used == 1 :
            status == STYXRPC_IO_CANCELLED && used == 0;
    }
    __atomic_store_n(&peer->released, 1, __ATOMIC_RELEASE);
    passed = passed && admission.polls >= 2 && admission.valid &&
        next(stream, 0, READ_UNIT) == STYXRPC_STREAM_OK;
    if (passed && peer->scenario == CancelWriteTag)
    {
        passed = styxrpc_vfs_file_write(control, 0, "w", 1, &used) == STYXRPC_IO_OK && used == 1;
    }
    return passed;
}
