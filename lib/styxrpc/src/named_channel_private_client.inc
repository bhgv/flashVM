/* Copyright (c) 2026 bhgv
 * EN: Use ordinary Styx I/O for private channel admission and polling.
 * RU: Вступление и опрос частного канала обычными файловыми операциями Styx.
 */

/* EN: Write value in a four-byte network-order capacity field.
 * RU: Записать value в четырёхбайтовом поле ёмкости в сетевом порядке. */
static void pack_capacity(unsigned char *bytes, uint32_t value)
{
    for (size_t i = STYXRPC_CHANNEL_COUNT_BYTES; i; --i)
    {
        bytes[i - 1] = (unsigned char)value;
        value >>= 8;
    }
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
StyxRpcIoOutcome styxrpc_channel_private_until(StyxClient *session, uint32_t capacity,
    const unsigned char *join, unsigned char token[STYXRPC_CHANNEL_TOKEN], StyxRpcVfsFile **out,
    StyxRpcNamedStop stop, void *state)
{
    if (!session || !token || !out)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    if (join)
    {
        StyxRpcVfsWait control = {stop, state, 0};
        StyxRpcIoOutcome status = bind_endpoint(session, STYXRPC_CHANNEL_JOIN, join, STYXRPC_CHANNEL_TOKEN,
            &control, out);
        if (status == STYXRPC_IO_OK)
        {
            memmove(token, join, STYXRPC_CHANNEL_TOKEN);
        }
        return status;
    }
    unsigned char body[STYXRPC_CHANNEL_COUNT_BYTES], *reply;
    StyxRpcVfsFile *file = NULL;
    size_t size;
    pack_capacity(body, capacity);
    StyxRpcIoOutcome status = carrier_command(session, STYXRPC_CHANNEL_NEW, body, sizeof(body),
        &reply, &size, &file, stop, state);
    if (status == STYXRPC_IO_OK)
    {
        if (size == STYXRPC_CHANNEL_TOKEN)
        {
            memcpy(token, reply, size);
            *out = file;
        }
        else
        {
            styxrpc_vfs_close(file, 0);
            status = STYXRPC_IO_FAILED;
        }
        free(reply);
    }
    return status;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
StyxRpcIoOutcome styxrpc_channel_try_recv(StyxRpcVfsFile *file, unsigned char **bytes, size_t *size,
    StyxRpcNamedStop stop, void *state)
{
    if (!file || !bytes || !size)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    const NamedWait wait = {stop, state, 0};
    StyxRpcIoOutcome status = submit(file, STYXRPC_CHANNEL_TRY_RECV, NULL, 0, &wait);
    size_t length;
    if (status == STYXRPC_IO_OK)
    {
        status = wait_reply(file, &length, &wait);
    }
    if (status == STYXRPC_IO_OK && length <= STYXRPC_NAMED_RECORD_MAX)
    {
        status = read_payload(file, &wait, length, bytes);
        if (status == STYXRPC_IO_OK)
        {
            *size = length;
        }
        return status;
    }
    return status == STYXRPC_IO_OK ? STYXRPC_IO_FAILED : status;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
StyxRpcIoOutcome styxrpc_channel_try_send(StyxRpcVfsFile *file, const void *bytes, size_t size,
    int *accepted, StyxRpcNamedStop stop, void *state)
{
    if (!file || !bytes || !size || size > STYXRPC_NAMED_RECORD_MAX || !accepted)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    const NamedWait wait = {stop, state, 0};
    StyxRpcIoOutcome status = submit(file, STYXRPC_CHANNEL_TRY_SEND, bytes, size, &wait);
    size_t length;
    if (status == STYXRPC_IO_OK)
    {
        status = wait_reply(file, &length, &wait);
    }
    if (status == STYXRPC_IO_OK && !length)
    {
        *accepted = 1;
    }
    else if (status == STYXRPC_IO_OK && length == 1)
    {
        unsigned char full;
        size_t used;
        status = styxrpc_vfs_file_read_until(file, STYXRPC_NAMED_REPLY, &full, 1, &used, stop, state);
        if (status == STYXRPC_IO_OK && used == 1 && !full)
        {
            *accepted = 0;
        }
        else if (status == STYXRPC_IO_OK)
        {
            status = STYXRPC_IO_FAILED;
        }
    }
    else if (status == STYXRPC_IO_OK)
    {
        status = STYXRPC_IO_FAILED;
    }
    return status;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
StyxRpcIoOutcome styxrpc_channel_private_state(StyxRpcVfsFile *file, uint32_t counts[3])
{
    if (!file || !counts)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    size_t size;
    unsigned char *reply;
    StyxRpcIoOutcome status = recv(file, STYXRPC_CHANNEL_STATE, &reply, &size, NULL);
    if (status == STYXRPC_IO_OK)
    {
        if (size == STYXRPC_CHANNEL_STATE_BYTES)
        {
            for (size_t i = 0; i < 3; ++i)
            {
                uint32_t count = 0;
                for (size_t j = 0; j < STYXRPC_CHANNEL_COUNT_BYTES; ++j)
                {
                    count = (count << 8) | reply[i * STYXRPC_CHANNEL_COUNT_BYTES + j];
                }
                counts[i] = count;
            }
        }
        else
        {
            status = STYXRPC_IO_FAILED;
        }
        free(reply);
    }
    return status;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
StyxRpcIoOutcome styxrpc_channel_private_capacity(StyxRpcVfsFile *file, uint32_t capacity)
{
    if (!file)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    unsigned char body[STYXRPC_CHANNEL_COUNT_BYTES];
    pack_capacity(body, capacity);
    return submit(file, STYXRPC_CHANNEL_CAPACITY, body, sizeof(body), NULL);
}
