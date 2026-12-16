/* Copyright (c) 2026 bhgv
 * EN: Exchange frames on named ports over the current Styx attachment.
 * RU: Обмен кадрами через именованные порты на текущем подключении Styx.
 */
#include "styxrpc/named_cell.h"
#include "styxrpc/named_srecord.h"
#include "styxrpc/diagnostics.h"
#include "named_value_wire.h"
#include "vfs_client_internal.h"
#include <stdlib.h>
#include <string.h>


/* EN: Optional stop hook and reply policy for one named exchange.
 * RU: Необязательная отмена и режим ожидания ответа одного именного обмена. */
typedef struct NamedWait
{
    StyxRpcNamedStop stop; /* Borrowed until this synchronous operation returns. */
    void *state;          /* Borrowed stop-hook data. */
    int pending;          /* Use an open-ended cancellable read for a channel acknowledgement. */
} NamedWait;


/* EN: Submit operation and its optional size-byte body on file. Apply wait's
 * stop hook to each chunk, and accept only a wholly confirmed frame.
 * RU: Отправить operation и необязательное тело из size байтов на file.
 * Проверять отмену из wait для каждого фрагмента и требовать подтверждения кадра. */
static StyxRpcIoOutcome submit(StyxRpcVfsFile *file, unsigned operation, const void *bytes, size_t size,
    const NamedWait *wait)
{
    unsigned char header[STYXRPC_NAMED_HEADER] = {(unsigned char)operation, (unsigned char)(size >> 24),
        (unsigned char)(size >> 16), (unsigned char)(size >> 8), (unsigned char)size};
    size_t used;
    StyxRpcNamedStop stop = wait ? wait->stop : NULL;
    void *state = wait ? wait->state : NULL;
    StyxRpcIoOutcome status = styxrpc_vfs_file_write_until(file, 0, header, sizeof(header), &used, stop, state);
    if (status != STYXRPC_IO_OK || used != sizeof(header))
    {
        return status == STYXRPC_IO_OK ? STYXRPC_IO_FAILED : status;
    }
    if (!size)
    {
        return STYXRPC_IO_OK;
    }
    size_t offset = sizeof(header);
    if (operation == STYXRPC_CELL_COMMIT || operation == STYXRPC_CELL_OFFER)
    {
        status = styxrpc_vfs_file_write_until(file, offset, bytes, STYXRPC_CELL_REVISION, &used, stop, state);
        if (status != STYXRPC_IO_OK || used != STYXRPC_CELL_REVISION)
        {
            return status == STYXRPC_IO_OK ? STYXRPC_IO_FAILED : status;
        }
        offset += STYXRPC_CELL_REVISION;
        bytes = (const unsigned char *)bytes + STYXRPC_CELL_REVISION;
        size -= STYXRPC_CELL_REVISION;
    }
    if (operation == STYXRPC_CELL_SET || operation == STYXRPC_CELL_COMMIT || operation == STYXRPC_CELL_OFFER)
    {
        status = styxrpc_vfs_effect_write(file, offset, bytes, size, &used, stop, state);
        return status == STYXRPC_IO_OK && used != size ? STYXRPC_IO_FAILED : status;
    }
    for (size_t at = 0; at < size; at += used)
    {
        size_t chunk = size - at > STYXRPC_VFS_TRANSFER_MAX ? STYXRPC_VFS_TRANSFER_MAX : size - at;
        status = styxrpc_vfs_file_write_until(file, offset + at, (const unsigned char *)bytes + at,
            chunk, &used, stop, state);
        if (status != STYXRPC_IO_OK || used != chunk)
        {
            return status == STYXRPC_IO_OK ? STYXRPC_IO_FAILED : status;
        }
    }
    return STYXRPC_IO_OK;
}


/* EN: Open a blank control fid on session under wait. Transfer it to out on
 * success, or retire it independently if the caller stops during admission.
 * RU: Открыть пустой управляющий fid в session с wait. Выдать его в out
 * при успехе либо освободить независимо при остановке подготовки. */
static StyxRpcIoOutcome open_service(StyxClient *session, StyxRpcVfsWait *wait, StyxFid **out)
{
    StyxFid *fid = NULL;
    StyxRpcIoOutcome status = styxrpc_vfs_control_walk(session, STYXRPC_NAMED_SERVICE, wait, &fid);
    if (status == STYXRPC_IO_OK)
    {
        status = styxrpc_vfs_control_open(fid, STYXRPC_FILE_RDWR, wait);
    }
    if (status == STYXRPC_IO_OK && !wait->stopped)
    {
        *out = fid;
        return STYXRPC_IO_OK;
    }
    styxrpc_vfs_control_close(fid, wait);
    return wait->stopped ? STYXRPC_IO_CANCELLED : status;
}


/* EN: Open a fresh endpoint and submit one binding command. Borrow bytes
 * and control, and give out the owned fid only after acknowledgement.
 * RU: Открыть новый fid и отправить команду привязки. Заимствовать bytes
 * и control, выдать собственный fid в out только после подтверждения. */
static StyxRpcIoOutcome bind_endpoint(StyxClient *session, unsigned operation, const void *bytes,
    size_t size, StyxRpcVfsWait *control, StyxRpcVfsFile **out)
{
    StyxRpcVfsFile *file = NULL;
    StyxRpcIoOutcome status = open_service(session, control, &file);
    if (status == STYXRPC_IO_OK)
    {
        const NamedWait wait = {control->stop ? styxrpc_vfs_control_poll : NULL, control, 0};
        status = submit(file, operation, bytes, size, &wait);
    }
    if (status == STYXRPC_IO_OK)
    {
        *out = file;
    }
    else
    {
        styxrpc_vfs_control_close(file, control);
    }
    return status;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
StyxRpcIoOutcome styxrpc_named_open_srecord_until(StyxClient *session, const char *path,
    unsigned slots, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state)
{
    unsigned char body[STYXRPC_VFS_PATH_MAX];
    if (!session || !out || slots > STYXRPC_NAMED_SLOTS || !styxrpc_named_path(path))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    size_t length = strlen(path);
    body[0] = (unsigned char)slots;
    memcpy(body + 1, path, length);
    StyxRpcVfsWait control = {stop, state, 0};
    return bind_endpoint(session, STYXRPC_NAMED_OPEN_SRECORD, body, length + 1, &control, out);
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
StyxRpcIoOutcome styxrpc_named_open_until(StyxClient *session, const char *path, StyxRpcVfsFile **out,
    StyxRpcNamedStop stop, void *state)
{
    return styxrpc_named_open_srecord_until(session, path, 0, out, stop, state);
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
StyxRpcIoOutcome styxrpc_named_open_buffered_until(StyxClient *session, const char *path,
    unsigned slots, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state)
{
    return slots ? styxrpc_named_open_srecord_until(session, path, slots, out, stop, state) :
        STYXRPC_IO_NOT_OPEN;
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
StyxRpcVfsFile *styxrpc_named_open(StyxClient *session, const char *path)
{
    StyxRpcVfsFile *file = NULL;
    return styxrpc_named_open_until(session, path, &file, NULL, NULL) == STYXRPC_IO_OK ? file : NULL;
}


/* EN: Borrow file and optional wait. Read the one reply prefix with a
 * cancellable native watch when the channel may have to wait for a peer.
 * RU: Прочитать один префикс через file и необязательный wait. Для ожидающего
 * участника канала использовать отменяемое нативное чтение. */
static StyxRpcIoOutcome wait_reply(StyxRpcVfsFile *file, size_t *size, const NamedWait *wait)
{
    unsigned char header[STYXRPC_NAMED_REPLY];
    size_t used;
    StyxRpcIoOutcome status;
    if (wait && wait->pending && styxclientfidwatchable(file))
    {
        if (wait->stop && wait->stop(wait->state))
        {
            return STYXRPC_IO_CANCELLED;
        }
        StyxCancel *cancel = wait->stop ? styxcancelcreatepoll(wait->stop, wait->state) : styxcancelcreate();
        if (!cancel)
        {
            return STYXRPC_IO_FAILED;
        }
        StyxTransfer part;
        styxclientreadwatch(file, 0, header, sizeof(header), cancel, &part);
        styxcancelfree(cancel);
        status = wait->stop && part.cancelled && !part.success ? STYXRPC_IO_CANCELLED :
            styxrpc_vfs_transfer_outcome(&part, sizeof(header));
        used = part.count;
    }
    else
    {
        status = styxrpc_vfs_file_read_until(file, 0, header, sizeof(header), &used,
            wait ? wait->stop : NULL, wait ? wait->state : NULL);
    }
    if (status != STYXRPC_IO_OK || used != sizeof(header))
    {
        return status == STYXRPC_IO_OK ? STYXRPC_IO_FAILED : status;
    }
    *size = ((uint32_t)header[0] << 24) | ((uint32_t)header[1] << 16) |
        ((uint32_t)header[2] << 8) | header[3];
    return STYXRPC_IO_OK;
}


/* EN: Read exactly length reply bytes following the header. Transfer ownership of the buffer.
 * RU: Прочитать ровно length байтов после заголовка. Передать владение буфером. */
static StyxRpcIoOutcome read_payload(StyxRpcVfsFile *file, const NamedWait *wait, size_t length, unsigned char **bytes)
{
    unsigned char *frame = length ? malloc(length) : NULL;
    if (length && !frame)
    {
        return STYXRPC_IO_FAILED;
    }
    for (size_t at = 0; at < length;)
    {
        size_t chunk = length - at > STYXRPC_VFS_TRANSFER_MAX ? STYXRPC_VFS_TRANSFER_MAX : length - at;
        size_t used;
        StyxRpcIoOutcome status = styxrpc_vfs_file_read_until(file, STYXRPC_NAMED_REPLY + at, frame + at, chunk, &used,
            wait ? wait->stop : NULL, wait ? wait->state : NULL);
        if (status != STYXRPC_IO_OK || used != chunk)
        {
            free(frame);
            return status == STYXRPC_IO_OK ? STYXRPC_IO_FAILED : status;
        }
        at += used;
    }
    *bytes = frame;
    return STYXRPC_IO_OK;
}


/* EN: Read one nonempty, bounded reply body on file. A pending wait allows a channel peer to arrive.
 * On success, give ownership of the buffer in bytes and its length in size to the caller.
 * RU: Прочитать непустое ограниченное тело ответа file. Режим ожидания допускает позднее подключение участника.
 * При успехе передать буфер bytes во владение и вернуть его размер в size. */
static StyxRpcIoOutcome read_frame(StyxRpcVfsFile *file, const NamedWait *wait, unsigned char **bytes, size_t *size, size_t max)
{
    size_t length;
    StyxRpcIoOutcome status = wait_reply(file, &length, wait);
    if (status != STYXRPC_IO_OK || !length || length > max)
    {
        return status == STYXRPC_IO_OK ? STYXRPC_IO_FAILED : status;
    }
    status = read_payload(file, wait, length, bytes);
    if (status == STYXRPC_IO_OK)
    {
        *size = length;
    }
    return status;
}


/* EN: Submit a zero-body receive or get request and fetch its reply.
 * RU: Отправить пустой запрос приёма или чтения ячейки и получить ответ. */
static StyxRpcIoOutcome recv(StyxRpcVfsFile *file, unsigned operation, unsigned char **bytes, size_t *size,
    const NamedWait *wait)
{
    if (!file || !bytes || !size)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcIoOutcome status = submit(file, operation, NULL, 0, wait);
    if (status != STYXRPC_IO_OK)
    {
        return status;
    }
    size_t maximum = STYXRPC_NAMED_MAX;
    if (operation == STYXRPC_NAMED_READ)
    {
        maximum = STYXRPC_NAMED_RECORD_MAX;
    }
    else if (operation == STYXRPC_CELL_SAMPLE || operation == STYXRPC_CELL_RECV_OFFER)
    {
        maximum = STYXRPC_CELL_VERSIONED_MAX;
    }
    return read_frame(file, wait, bytes, size, maximum);
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
StyxRpcIoOutcome styxrpc_named_recv(StyxRpcVfsFile *file, unsigned char **bytes, size_t *size)
{
    return styxrpc_named_recv_until(file, bytes, size, NULL, NULL);
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
StyxRpcIoOutcome styxrpc_named_send(StyxRpcVfsFile *file, const void *bytes, size_t size)
{
    return styxrpc_named_send_until(file, bytes, size, NULL, NULL);
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
StyxRpcIoOutcome styxrpc_named_recv_until(StyxRpcVfsFile *file, unsigned char **bytes, size_t *size,
    StyxRpcNamedStop stop, void *state)
{
    const NamedWait wait = {stop, state, 1};
    return recv(file, STYXRPC_NAMED_READ, bytes, size, &wait);
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
StyxRpcIoOutcome styxrpc_named_send_until(StyxRpcVfsFile *file, const void *bytes, size_t size,
    StyxRpcNamedStop stop, void *state)
{
    const NamedWait wait = {stop, state, 1};
    if (!file || !bytes || !size || size > STYXRPC_NAMED_RECORD_MAX)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcIoOutcome status = submit(file, STYXRPC_NAMED_WRITE, bytes, size, &wait);
    size_t length;
    if (status == STYXRPC_IO_OK)
    {
        status = wait_reply(file, &length, &wait);
    }
    return status == STYXRPC_IO_OK && length ? STYXRPC_IO_FAILED : status;
}


#include "named_cell_client.inc"


/* EN: Complete one carrier control operation. Retire any temporary fid on
 * failed or incomplete replies. On success transfer an optional reply and fid.
 * RU: Завершить управление носителем. При неполном ответе закрыть временный fid.
 * При успехе передать ответ и fid, если он запрошен. */
static StyxRpcIoOutcome carrier_command(StyxClient *session, unsigned op, const void *body, size_t length,
    unsigned char **bytes, size_t *size, StyxRpcVfsFile **lease, StyxRpcNamedStop stop, void *state)
{
    if (!session || (!body && length))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcVfsWait control = {stop, state, 0};
    StyxRpcVfsFile *file = NULL;
    StyxRpcIoOutcome status = bind_endpoint(session, op, body, length, &control, &file);
    if (status == STYXRPC_IO_OK && bytes)
    {
        const NamedWait wait = {stop ? styxrpc_vfs_control_poll : NULL, &control, 0};
        status = read_frame(file, &wait, bytes, size, op == STYXRPC_CARRIER_RESERVE ?
            STYXRPC_CARRIER_TICKET : op == STYXRPC_CARRIER_TAKE ? STYXRPC_NAMED_CARRIER_MAX : STYXRPC_NAMED_MAX);
    }
    if (status == STYXRPC_IO_OK && lease)
    {
        *lease = file;
    }
    else
    {
        styxrpc_vfs_control_close(file, &control);
    }
    return status;
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
StyxRpcIoOutcome styxrpc_carrier_reserve_until(StyxClient *session, const void *frame, size_t size,
    unsigned char token[STYXRPC_CARRIER_TICKET], StyxRpcNamedStop stop, void *state)
{
    if (!token || styxrpc_named_carrier_class(frame, size) != 2)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    unsigned char *reply;
    size_t used;
    StyxRpcIoOutcome status = carrier_command(session, STYXRPC_CARRIER_RESERVE, frame, size,
        &reply, &used, NULL, stop, state);
    if (status == STYXRPC_IO_OK)
    {
        if (used == STYXRPC_CARRIER_TICKET)
        {
            memcpy(token, reply, used);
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
StyxRpcIoOutcome styxrpc_carrier_take_until(StyxClient *session, const unsigned char token[STYXRPC_CARRIER_TICKET],
    unsigned char **bytes, size_t *size, StyxRpcVfsFile **lease, StyxRpcNamedStop stop, void *state)
{
    if (!bytes || !size || !lease)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    return carrier_command(session, STYXRPC_CARRIER_TAKE, token, STYXRPC_CARRIER_TICKET,
        bytes, size, lease, stop, state);
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
StyxRpcIoOutcome styxrpc_carrier_drop(StyxClient *session, const unsigned char token[STYXRPC_CARRIER_TICKET])
{
    return carrier_command(session, STYXRPC_CARRIER_DROP, token, STYXRPC_CARRIER_TICKET,
        NULL, NULL, NULL, NULL, NULL);
}


/* EN/RU: See named_srecord.h. / См. named_srecord.h. */
StyxRpcIoOutcome styxrpc_named_hold_record_until(StyxClient *session, const void *frame, size_t size,
    StyxRpcVfsFile **lease, StyxRpcNamedStop stop, void *state)
{
    if (!lease || !frame || !size || size > STYXRPC_NAMED_RECORD_MAX)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    return carrier_command(session, STYXRPC_NAMED_HOLD_RECORD, frame, size, NULL, NULL, lease, stop, state);
}


/* EN/RU: See diagnostics.h. / См. diagnostics.h. */
StyxRpcIoOutcome styxrpc_named_diagnostics_fetch(StyxClient *session, unsigned char **bytes, size_t *size)
{
    if (!bytes || !size)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    return carrier_command(session, STYXRPC_NAMED_STATS, NULL, 0, bytes, size, NULL, NULL, NULL);
}

#include "named_channel_private_client.inc"
