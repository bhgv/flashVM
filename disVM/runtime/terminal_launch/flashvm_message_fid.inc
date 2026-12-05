/* Copyright (c) 2026 bhgv
 * EN: Construct the existing message client on one qualified device fid.
 * RU: Собрать штатного клиента сообщений с точным fid устройства.
 */
#include "terminal_launch/flashvm_device.h"


/* EN/RU: See flashvm_device.h. / См. flashvm_device.h. */
StyxRpcStatus dvm_flashvm_message_fid(StyxClient *client, StyxFid *file,
    const StyxRpcMessageSpec *spec, StyxRpcMessagePort **out)
{
    ClientMessagePort *opened = file ? calloc(1, sizeof(*opened)) : NULL;
    StyxRpcVfsWait wait = {0};
    if (!opened || !out || !styxrpc_message_config(&opened->config, spec) ||
        !styxrpc_message_port_init(&opened->port, &opened->config) ||
        styxrpc_vfs_control_open(file, STYXRPC_FILE_RDWR, &wait) != STYXRPC_IO_OK)
    {
        styxclientclunk(file);
        free(opened);
        return STYXRPC_INVALID;
    }
    opened->port.client = 1;
    opened->session = client;
    opened->file = file;
    opened->forwarded = 1;
    *out = &opened->port;
    return STYXRPC_OK;
}
