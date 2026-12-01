/* Copyright (c) 2026 bhgv
 * EN: Resolve one reference on the exact issuer session.
 * RU: Разрешить ссылку в точной сессии владельца.
 */
#include "styxrpc/variable_ref.h"
#include "styxrpc/module_ref.h"
#include "vfs_client_internal.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>


/* EN/RU: See variable_ref.h. / См. variable_ref.h. */
StyxRpcIoOutcome styxrpc_int_ref_open_until(StyxClient *issuer, const StyxRpcIntRef *ref, StyxRpcVfsFile **out,
    StyxRpcVfsStop stop, void *state)
{
    if (!issuer || !ref || !out || ref->pid < STYXRPC_INT_REF_FIRST_PID ||
        (ref->writable != 0 && ref->writable != 1))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    char path[sizeof(".prog/4294967295/.var/ref")];
    snprintf(path, sizeof(path), ".prog/%" PRIu32 "/.var/ref", ref->pid);
    StyxRpcVfsWait wait = {stop, state, 0};
    StyxRpcVfsFile *file = NULL;
    uint64_t identity;
    StyxRpcIoOutcome status = styxrpc_vfs_int_open_identified_until(issuer, path, ref->writable, &file, &identity,
        stop ? styxrpc_vfs_control_poll : NULL, &wait);
    if (status != STYXRPC_IO_OK)
    {
        return status;
    }
    if ((identity >> 32) != ref->pid)
    {
        styxrpc_vfs_control_close(file, &wait);
        return STYXRPC_IO_NOT_OPEN;
    }
    *out = file;
    return STYXRPC_IO_OK;
}


/* EN/RU: See variable_ref.h. / См. variable_ref.h. */
StyxRpcIoOutcome styxrpc_int_ref_open(StyxClient *issuer, const StyxRpcIntRef *ref, StyxRpcVfsFile **out)
{
    return styxrpc_int_ref_open_until(issuer, ref, out, NULL, NULL);
}


/* EN/RU: See vfs_client_internal.h. / См. vfs_client_internal.h. */
StyxRpcIoOutcome styxrpc_module_ref_pin(StyxClient *issuer, StyxRpcModuleRef *ref,
    StyxRpcVfsFile **out, StyxRpcVfsWait *wait)
{
    if (!issuer || !ref || !out || !styxrpc_module_ref_value_size(ref->kind) ||
        (ref->writable != 0 && ref->writable != 1) ||
        !memchr(ref->path, 0, sizeof(ref->path)) || !styxrpc_module_ref_path(ref->path))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcVfsFile *file;
    StyxRpcIoOutcome status = styxrpc_vfs_open_variable_fid(issuer, ref->path, ref->writable, wait, &file);
    if (status != STYXRPC_IO_OK)
    {
        return status;
    }
    StyxMeta info;
    status = styxrpc_vfs_control_stat(file, &info, wait, STYXRPC_IO_FAILED);
    if (status != STYXRPC_IO_OK || info.directory ||
        info.length != styxrpc_module_ref_value_size(ref->kind) ||
        (ref->node && info.identity != ref->node))
    {
        styxrpc_vfs_control_close(file, wait);
        return status == STYXRPC_IO_OK ? STYXRPC_IO_NOT_OPEN : status;
    }
    ref->node = info.identity;
    *out = file;
    return STYXRPC_IO_OK;
}


/* EN/RU: See module_ref.h. / См. module_ref.h. */
StyxRpcIoOutcome styxrpc_module_ref_open_remote_until(StyxClient *issuer, const StyxRpcModuleRef *ref,
    StyxRpcVfsFile **out, StyxRpcVfsStop stop, void *state)
{
    if (!ref || !ref->node)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxRpcModuleRef exact = *ref;
    StyxRpcVfsWait wait = {stop, state, 0};
    return styxrpc_module_ref_pin(issuer, &exact, out, &wait);
}


/* EN/RU: See module_ref.h. / См. module_ref.h. */
StyxRpcIoOutcome styxrpc_module_ref_open_remote(StyxClient *issuer, const StyxRpcModuleRef *ref,
    StyxRpcVfsFile **out)
{
    return styxrpc_module_ref_open_remote_until(issuer, ref, out, NULL, NULL);
}


/* EN/RU: See module_ref.h. / См. module_ref.h. */
StyxRpcIoOutcome styxrpc_module_ref_read_bytes_until(StyxRpcVfsFile *file, unsigned kind,
    void *bytes, size_t capacity, size_t *used, StyxRpcVfsStop stop, void *state)
{
    size_t extent = styxrpc_module_ref_value_size(kind);
    size_t minimum = kind == STYXRPC_MODULE_REF_STRING ? STYXRPC_MODULE_REF_STRING_HEADER : extent;
    if (!file || !bytes || !used || !extent || capacity < minimum)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    size_t count = capacity < extent ? capacity : extent;
    unsigned char snapshot[STYXRPC_MODULE_REF_STRING_SIZE];
    StyxTransfer part;
    styxclientreaduntil(file, 0, snapshot, count, stop, state, &part);
    if (stop && part.cancelled && !part.success)
    {
        return STYXRPC_IO_CANCELLED;
    }
    StyxRpcIoOutcome status = styxrpc_vfs_transfer_outcome(&part, count);
    if (status != STYXRPC_IO_OK)
    {
        return status;
    }
    if (!styxrpc_module_ref_value_valid(kind, snapshot, part.count))
    {
        return STYXRPC_IO_FAILED;
    }
    memcpy(bytes, snapshot, part.count);
    *used = part.count;
    return STYXRPC_IO_OK;
}


/* EN/RU: See module_ref.h. / См. module_ref.h. */
StyxRpcIoOutcome styxrpc_module_ref_write_bytes_until(StyxRpcVfsFile *file, unsigned kind,
    const void *bytes, size_t size, StyxRpcVfsStop stop, void *state)
{
    if (!file || !styxrpc_module_ref_value_valid(kind, bytes, size))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    StyxTransfer part;
    styxclientwriteuntil(file, 0, bytes, size, stop, state, &part);
    if (stop && part.cancelled && !part.success && !part.uncertain)
    {
        return STYXRPC_IO_CANCELLED;
    }
    StyxRpcIoOutcome status = styxrpc_vfs_transfer_outcome(&part, size);
    return status == STYXRPC_IO_OK && part.count != size ? STYXRPC_IO_FAILED : status;
}
