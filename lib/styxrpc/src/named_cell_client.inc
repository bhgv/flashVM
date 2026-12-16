/* Copyright (c) 2026 bhgv
 * EN: Create, hold and revise leased cells through the named Styx service.
 * RU: Создание, удержание и изменение ячеек через именованную службу Styx.
 */


/* EN: Create one endpoint with its staged untyped or typed body and read its token.
 * RU: Создать endpoint с подготовленным обычным или типизированным телом и прочитать жетон. */
static StyxRpcIoOutcome create_cell_until(StyxClient *session, unsigned operation, const void *frame, size_t size,
    void *token, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state)
{
    StyxRpcVfsWait control = {stop, state, 0};
    StyxRpcVfsFile *file = NULL;
    StyxRpcIoOutcome status = bind_endpoint(session, operation, frame, size, &control, &file);
    if (status == STYXRPC_IO_OK)
    {
        const NamedWait wait = {stop ? styxrpc_vfs_control_poll : NULL, &control, 0};
        unsigned char *reply;
        size_t returned;
        status = read_frame(file, &wait, &reply, &returned, STYXRPC_CELL_TOKEN);
        if (status == STYXRPC_IO_OK)
        {
            if (returned == STYXRPC_CELL_TOKEN)
            {
                memcpy(token, reply, STYXRPC_CELL_TOKEN);
                *out = file;
                free(reply);
                return STYXRPC_IO_OK;
            }
            free(reply);
            status = STYXRPC_IO_FAILED;
        }
    }
    styxrpc_vfs_control_close(file, &control);
    return status;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_create_until(StyxClient *session, const void *frame, size_t size,
    void *token, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state)
{
    if (!session || !out || !token || !styxrpc_cell_accepts(STYXRPC_CELL_ANY, frame, size))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    return create_cell_until(session, STYXRPC_CELL_NEW, frame, size, token, out, stop, state);
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_create_typed_until(StyxClient *session, unsigned type, const void *frame,
    size_t size, void *token, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state)
{
    if (!session || !out || !token || type == STYXRPC_CELL_ANY || !styxrpc_cell_accepts(type, frame, size))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    unsigned char *request = malloc(size + STYXRPC_CELL_TYPE_PREFIX);
    if (!request)
    {
        return STYXRPC_IO_FAILED;
    }
    request[0] = (unsigned char)type;
    memcpy(request + STYXRPC_CELL_TYPE_PREFIX, frame, size);
    StyxRpcIoOutcome result = create_cell_until(session, STYXRPC_CELL_NEW_TYPED, request,
        size + STYXRPC_CELL_TYPE_PREFIX, token, out, stop, state);
    free(request);
    return result;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcVfsFile *styxrpc_cell_create(StyxClient *session, const void *frame, size_t size, void *token)
{
    StyxRpcVfsFile *file = NULL;
    return styxrpc_cell_create_until(session, frame, size, token, &file, NULL, NULL) == STYXRPC_IO_OK ? file : NULL;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_attach_until(StyxClient *session, const void *token, StyxRpcVfsFile **out,
    StyxRpcNamedStop stop, void *state)
{
    if (!session || !out || !token)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcVfsWait control = {stop, state, 0};
    return bind_endpoint(session, STYXRPC_CELL_ATTACH, token, STYXRPC_CELL_TOKEN, &control, out);
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcVfsFile *styxrpc_cell_attach(StyxClient *session, const void *token)
{
    StyxRpcVfsFile *file = NULL;
    return styxrpc_cell_attach_until(session, token, &file, NULL, NULL) == STYXRPC_IO_OK ? file : NULL;
}


/* EN: Read a checked value from file using wait. Publish the owned buffer and
 * its length only after receiving the complete frame.
 * RU: Прочитать проверенное значение из file с wait. Выдать собственный буфер
 * и его длину только после получения полного кадра. */
static StyxRpcIoOutcome read_cell(StyxRpcVfsFile *file, const NamedWait *wait, unsigned char **bytes, size_t *size)
{
    unsigned char *frame;
    size_t length;
    StyxRpcIoOutcome status = recv(file, STYXRPC_CELL_GET, &frame, &length, wait);
    if (status != STYXRPC_IO_OK)
    {
        return status;
    }
    if (!styxrpc_cell_value(frame, length))
    {
        free(frame);
        return STYXRPC_IO_FAILED;
    }
    *bytes = frame;
    *size = length;
    return STYXRPC_IO_OK;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_get(StyxRpcVfsFile *file, unsigned char **bytes, size_t *size)
{
    return bytes && size ? read_cell(file, NULL, bytes, size) : STYXRPC_IO_NOT_OPEN;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_set(StyxRpcVfsFile *file, const void *bytes, size_t size)
{
    if (!file || !styxrpc_cell_value(bytes, size))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    return submit(file, STYXRPC_CELL_SET, bytes, size, NULL);
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_read_until(StyxClient *session, const void *token, unsigned char **bytes,
    size_t *size, StyxRpcNamedStop stop, void *state)
{
    if (!session || !token || !bytes || !size)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcVfsWait control = {stop, state, 0};
    StyxRpcVfsFile *file = NULL;
    StyxRpcIoOutcome status = bind_endpoint(session, STYXRPC_CELL_ATTACH, token, STYXRPC_CELL_TOKEN, &control, &file);
    if (status == STYXRPC_IO_OK)
    {
        const NamedWait wait = {stop ? styxrpc_vfs_control_poll : NULL, &control, 0};
        status = read_cell(file, &wait, bytes, size);
    }
    styxrpc_vfs_control_close(file, &control);
    return status;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_write_until(StyxClient *session, const void *token, const void *frame,
    size_t size, StyxRpcNamedStop stop, void *state)
{
    if (!session || !token || !styxrpc_cell_value(frame, size))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcVfsWait control = {stop, state, 0};
    StyxRpcVfsFile *file = NULL;
    StyxRpcIoOutcome status = bind_endpoint(session, STYXRPC_CELL_ATTACH, token, STYXRPC_CELL_TOKEN, &control, &file);
    if (status == STYXRPC_IO_OK)
    {
        const NamedWait wait = {stop ? styxrpc_vfs_control_poll : NULL, &control, 0};
        status = submit(file, STYXRPC_CELL_SET, frame, size, &wait);
    }
    styxrpc_vfs_control_close(file, &control);
    return status;
}


/* EN: Validate a versioned reply and move its graph or value to the buffer start.
 * RU: Проверить ответ с ревизией и перенести граф или значение в начало буфера. */
static int unpack_revision(unsigned char *bytes, size_t length, uint64_t *revision)
{
    uint64_t version = 0;
    for (size_t i = 0; i < STYXRPC_CELL_REVISION; ++i)
    {
        version = (version << 8) | bytes[i];
    }
    if (!version)
    {
        return 0;
    }
    memmove(bytes, bytes + STYXRPC_CELL_REVISION, length - STYXRPC_CELL_REVISION);
    *revision = version;
    return 1;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_sample_until(StyxClient *session, const void *token,
    uint64_t *revision, unsigned char **frame, size_t *size, StyxRpcNamedStop stop, void *state)
{
    if (!session || !token || !revision || !frame || !size)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcVfsWait control = {stop, state, 0};
    StyxRpcVfsFile *file = NULL;
    StyxRpcIoOutcome status = bind_endpoint(session, STYXRPC_CELL_ATTACH, token, STYXRPC_CELL_TOKEN, &control, &file);
    unsigned char *bytes = NULL;
    size_t length = 0;
    if (status == STYXRPC_IO_OK)
    {
        const NamedWait wait = {stop ? styxrpc_vfs_control_poll : NULL, &control, 0};
        status = recv(file, STYXRPC_CELL_SAMPLE, &bytes, &length, &wait);
    }
    styxrpc_vfs_control_close(file, &control);
    if (status != STYXRPC_IO_OK)
    {
        return status;
    }
    if (length <= STYXRPC_CELL_REVISION || !styxrpc_cell_value(bytes + STYXRPC_CELL_REVISION,
        length - STYXRPC_CELL_REVISION) || !unpack_revision(bytes, length, revision))
    {
        free(bytes);
        return STYXRPC_IO_FAILED;
    }
    *size = length - STYXRPC_CELL_REVISION;
    *frame = bytes;
    return STYXRPC_IO_OK;
}


/* EN: Send revision and value on the borrowed fid, then decode its one-byte result.
 * If submission succeeded but its result was lost, report uncertainty.
 * RU: Передать ревизию и значение через fid и разобрать однобайтный результат.
 * Потерю ответа после отправки считать неопределённым исходом. */
static StyxRpcIoOutcome versioned_write(StyxRpcVfsFile *file, unsigned operation, uint64_t revision,
    const void *frame, size_t size, int *applied, const NamedWait *wait)
{
    size_t length = STYXRPC_CELL_REVISION + size;
    unsigned char *request = malloc(length);
    if (!request)
    {
        return STYXRPC_IO_FAILED;
    }
    for (size_t i = STYXRPC_CELL_REVISION; i; --i)
    {
        request[i - 1] = (unsigned char)revision;
        revision >>= 8;
    }
    memcpy(request + STYXRPC_CELL_REVISION, frame, size);
    StyxRpcIoOutcome status = submit(file, operation, request, length, wait);
    free(request);
    if (status != STYXRPC_IO_OK)
    {
        return status;
    }
    unsigned char *reply;
    size_t reply_size;
    status = read_frame(file, wait, &reply, &reply_size, 1);
    if (status != STYXRPC_IO_OK)
    {
        return STYXRPC_IO_UNCERTAIN;
    }
    const unsigned int result = reply[0];
    free(reply);
    if (result > 1)
    {
        return STYXRPC_IO_UNCERTAIN;
    }
    *applied = (int)result;
    return STYXRPC_IO_OK;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_commit_until(StyxClient *session, const void *token,
    uint64_t revision, const void *frame, size_t size, int *applied, StyxRpcNamedStop stop, void *state)
{
    if (!session || !token || !revision || !applied || !styxrpc_cell_value(frame, size))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcVfsWait control = {stop, state, 0};
    StyxRpcVfsFile *file = NULL;
    StyxRpcIoOutcome status = bind_endpoint(session, STYXRPC_CELL_ATTACH, token, STYXRPC_CELL_TOKEN, &control, &file);
    if (status == STYXRPC_IO_OK)
    {
        const NamedWait wait = {stop ? styxrpc_vfs_control_poll : NULL, &control, 0};
        status = versioned_write(file, STYXRPC_CELL_COMMIT, revision, frame, size, applied, &wait);
    }
    styxrpc_vfs_control_close(file, &control);
    return status;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_commit(StyxRpcVfsFile *file, uint64_t revision,
    const void *frame, size_t size, int *applied)
{
    if (!file || !revision || !applied || !styxrpc_cell_value(frame, size))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    return versioned_write(file, STYXRPC_CELL_COMMIT, revision, frame, size, applied, NULL);
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_offer(StyxRpcVfsFile *file, uint64_t revision,
    const void *frame, size_t size, int *queued)
{
    if (!file || !revision || !queued || !frame || !size || size > STYXRPC_NAMED_MAX ||
        *(const unsigned char *)frame != STYXRPC_NAMED_VALUE || !styxrpc_named_field_value(frame, size))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    return versioned_write(file, STYXRPC_CELL_OFFER, revision, frame, size, queued, NULL);
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
StyxRpcIoOutcome styxrpc_cell_recv_offer(StyxRpcVfsFile *file, uint64_t *revision,
    unsigned char **frame, size_t *size)
{
    if (!file || !revision || !frame || !size)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    unsigned char *bytes;
    size_t length;
    const StyxRpcIoOutcome status = recv(file, STYXRPC_CELL_RECV_OFFER, &bytes, &length, NULL);
    if (status != STYXRPC_IO_OK)
    {
        return status;
    }
    if (length == 1 && bytes[0] == STYXRPC_NAMED_NULL)
    {
        free(bytes);
        *revision = 0;
        *frame = NULL;
        *size = 0;
        return STYXRPC_IO_OK;
    }
    if (length <= STYXRPC_CELL_REVISION || bytes[STYXRPC_CELL_REVISION] != STYXRPC_NAMED_VALUE ||
        !styxrpc_named_field_value(bytes + STYXRPC_CELL_REVISION, length - STYXRPC_CELL_REVISION) ||
        !unpack_revision(bytes, length, revision))
    {
        free(bytes);
        return STYXRPC_IO_FAILED;
    }
    *frame = bytes;
    *size = length - STYXRPC_CELL_REVISION;
    return STYXRPC_IO_OK;
}
