/* Copyright (c) 2026 bhgv
 * EN: Share exact UniBus request, reply and cancellation handling between channel operations and live fields.
 * RU: Общая обработка запроса, ответа и отмены UniBus для операций каналов и живых полей.
 */


/* EN: Write a complete request and accumulate its framed reply on one fid.
 * RU: Записать полный запрос и собрать ответ с того же fid. */
static int exchange(DVM_Provider *context, const unsigned char *token, const unsigned char *bytes, size_t size,
    unsigned char *reply, size_t capacity, size_t *received)
{
    DVM_VfsHandle fid = {0};
    if (dvm_provider_open(context, token ? "." : ".unibus", "rw", &fid) != FVM_OK)
    {
        return 0;
    }
    if (token)
    {
        DVM_IoResult sent = dvm_vfs_write_chunk(&fid, token, STYX_CHANNEL_EXPORT_TOKEN_SIZE);
        if (sent.status != FVM_OK || (sent.flags & DVM_IO_UNCERTAIN) || sent.count != STYX_CHANNEL_EXPORT_TOKEN_SIZE)
        {
            dvm_vfs_close(&fid);
            return 0;
        }
    }
    int valid = 0;
    size_t offset = 0;
    while (offset < size && !dvm_cancel_requested(dvm_cancel_current()))
    {
        DVM_IoResult sent = dvm_vfs_write_chunk(&fid, bytes + offset, size - offset);
        if (sent.status != FVM_OK || (sent.flags & DVM_IO_UNCERTAIN) ||
            !sent.count || sent.count > size - offset)
        {
            break;
        }
        offset += sent.count;
    }
    if (token && offset == size)
    {
        long position;
        if (dvm_vfs_seek(&fid, 0, FVM_FILE_SEEK_START, &position) != FVM_OK || position != 0)
        {
            dvm_vfs_close(&fid);
            return 0;
        }
    }
    size_t used = 0;
    while (offset == size && used < capacity &&
        !dvm_cancel_requested(dvm_cancel_current()))
    {
        DVM_IoResult got = dvm_vfs_read_chunk(&fid, reply + used, capacity - used);
        if (got.status != FVM_OK || (got.flags & DVM_IO_UNCERTAIN) || got.count > capacity - used)
        {
            break;
        }
        if (!got.count)
        {
            fvm_port_thread_sleep_us(1000);
            continue;
        }
        used += got.count;
        FVM_SRecord record;
        size_t extent;
        FVM_SResult parsed = fvm_srecord_read(reply, used, capacity, &record, &extent);
        if (parsed != FVM_S_MORE)
        {
            valid = parsed == FVM_S_OK && extent == used;
            break;
        }
    }
    dvm_vfs_close(&fid);
    *received = used;
    return valid;
}


/* EN: Exchange copied bytes under the exact route's cancellation source.
 * RU: Обменять копии байтов под токеном отмены точного маршрута. */
static void channel_rpc(DVM_Provider *context, DVM_Cancel *cancel, const unsigned char *token,
    const unsigned char *bytes, size_t size, unsigned char *reply, size_t *received)
{
    DVM_VfsWait *wait;
    DVM_Cancel *parent = dvm_cancel_current();
    int native = dvm_vfs_path_enter_cancel(&wait, parent ? parent : (token ? NULL : cancel));
    if (native < 0)
    {
        error("remote channel operation cancelled");
    }
    int valid = exchange(context, token, bytes, size, reply, DVM_CHANNEL_BUS_WIRE, received);
    int cancelled = dvm_vfs_wait_end(wait);
    dvm_runtime_gc_native_enter(native);
    if (cancelled || !valid)
    {
        error(cancelled ? "remote channel operation cancelled" : "remote channel operation failed");
    }
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_fields_exchange(DVM_Provider *peer, DVM_Cancel *scope, const unsigned char *token,
    const void *request, size_t size,
    void *reply, size_t capacity, size_t *received)
{
    DVM_Cancel *current = dvm_cancel_current();
    DVM_Cancel *combined = NULL;
    DVM_CancelTap *route_tap = NULL, *caller_tap = NULL;
    if (current && current != scope)
    {
        combined = dvm_cancel_create();
        route_tap = combined ? dvm_cancel_forward(scope, combined) : NULL;
        caller_tap = route_tap ? dvm_cancel_forward(current, combined) : NULL;
    }
    DVM_VfsWait *wait;
    int native = current && current != scope && !caller_tap ? -1 :
        dvm_vfs_path_enter_cancel(&wait, combined ? combined : scope);
    int valid = 0;
    if (native >= 0)
    {
        valid = exchange(peer, token, request, size, reply, capacity, received);
        int cancelled = dvm_vfs_wait_end(wait);
        dvm_runtime_gc_native_enter(native);
        valid = valid && !cancelled;
    }
    dvm_cancel_unsubscribe(caller_tap);
    dvm_cancel_unsubscribe(route_tap);
    dvm_cancel_release(combined);
    return valid;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_fields_hold(DVM_Provider *peer, DVM_Cancel *scope, DVM_VfsHandle *out)
{
    DVM_VfsWait *wait;
    int native = dvm_vfs_path_enter_cancel(&wait, scope);
    if (native < 0)
    {
        return 0;
    }
    int valid = dvm_provider_open(peer, ".unibus", "r", out) == FVM_OK;
    int cancelled = dvm_vfs_wait_end(wait);
    dvm_runtime_gc_native_enter(native);
    return valid && !cancelled;
}
