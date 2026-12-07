/* Copyright (c) 2026 bhgv
 * EN: Exercise anonymous enrollment, FIFO growth and capability retirement on real Styx mounts.
 * RU: Проверить безымянное подключение, рост FIFO и отзыв жетона на реальных сессиях Styx.
 */

/* EN: Join one private port on two clients and verify exact FIFO order and final clunk.
 * RU: Подключить один частный порт к двум клиентам и проверить порядок и последний clunk. */
static int private_fifo(StyxClient *sender, StyxClient *receiver)
{
    unsigned char token[STYXRPC_CHANNEL_TOKEN], joined[STYXRPC_CHANNEL_TOKEN];
    StyxRpcVfsFile *writer = NULL, *reader = NULL;
    unsigned char *reply = NULL;
    size_t size = 0;
    uint32_t counts[3];
    int accepted = 0;
    int ok = styxrpc_channel_private_until(sender, 0, NULL, token, &writer, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_channel_private_until(receiver, 0, token, joined, &reader, NULL, NULL) == STYXRPC_IO_OK &&
        !memcmp(token, joined, sizeof(token)) &&
        styxrpc_channel_try_recv(reader, &reply, &size, NULL, NULL) == STYXRPC_IO_OK && !size && !reply;
    free(reply);
    reply = NULL;
    for (unsigned i = 0; i < 17 && ok; ++i)
    {
        unsigned char wire[FVM_SUNIFIED_OVERHEAD + 1U], body = (unsigned char)i;
        size_t used;
        ok = fvm_sunified_write(STYXRPC_SRECORD_BYTE, &body, 1, wire, sizeof(wire), &used) == FVM_S_OK &&
            styxrpc_channel_try_send(writer, wire, used, &accepted, NULL, NULL) == STYXRPC_IO_OK && accepted;
    }
    ok = ok && styxrpc_channel_private_state(writer, counts) == STYXRPC_IO_OK &&
        counts[0] == 17 && counts[1] == 0 && counts[2] == 0 &&
        styxrpc_channel_private_capacity(writer, 1) == STYXRPC_IO_OK;
    if (ok)
    {
        unsigned char wire[FVM_SUNIFIED_OVERHEAD + 1U], body = 99;
        size_t used;
        ok = fvm_sunified_write(STYXRPC_SRECORD_BYTE, &body, 1, wire, sizeof(wire), &used) == FVM_S_OK &&
            styxrpc_channel_try_send(writer, wire, used, &accepted, NULL, NULL) == STYXRPC_IO_OK && !accepted;
    }
    styxrpc_vfs_close(writer, 0);
    writer = NULL;
    for (unsigned i = 0; i < 17 && ok; ++i)
    {
        FVM_SUnified view;
        ok = styxrpc_channel_try_recv(reader, &reply, &size, NULL, NULL) == STYXRPC_IO_OK &&
            styxrpc_named_srecord_read(reply, size, &view) && view.tag == STYXRPC_SRECORD_BYTE &&
            view.body_size == 1 && view.body[0] == i;
        free(reply);
        reply = NULL;
    }
    styxrpc_vfs_close(reader, 0);
    ok = ok && styxrpc_channel_private_until(sender, 0, token, joined, &writer, NULL, NULL) != STYXRPC_IO_OK &&
        styxrpc_named_diagnostics_fetch(receiver, &reply, &size) == STYXRPC_IO_OK && size;
    free(reply);
    styxrpc_vfs_close(writer, 0);
    return ok;
}
