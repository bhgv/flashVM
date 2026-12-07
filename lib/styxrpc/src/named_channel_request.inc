/* Copyright (c) 2026 bhgv
 * EN: Check and allocate staging for a named-control request header.
 * RU: Проверять заголовок управляющего запроса и выделять память для его приёма.
 */


/* EN: Check the requested operation and length against the bound fid role.
 * RU: Проверить операцию и длину с учётом роли открытого fid. */
static int valid_body(const StyxRpcNamedEndpoint *endpoint, unsigned operation, size_t length)
{
    if (endpoint->channel)
    {
        return (operation == STYXRPC_NAMED_READ && !length) ||
            (operation == STYXRPC_NAMED_WRITE && length && length <= STYXRPC_NAMED_MAX) ||
            (!endpoint->channel->path[0] &&
                ((operation == STYXRPC_CHANNEL_TRY_RECV && !length) ||
                 (operation == STYXRPC_CHANNEL_TRY_SEND && length && length <= STYXRPC_NAMED_MAX) ||
                 (operation == STYXRPC_CHANNEL_STATE && !length) ||
                 (operation == STYXRPC_CHANNEL_CAPACITY && length == STYXRPC_CHANNEL_COUNT_BYTES)));
    }
    if (endpoint->cell)
    {
        return ((operation == STYXRPC_CELL_GET || operation == STYXRPC_CELL_SAMPLE) && !length) ||
            (operation == STYXRPC_CELL_SET && length && length <= STYXRPC_NAMED_MAX) ||
            (operation == STYXRPC_CELL_COMMIT && length > STYXRPC_CELL_REVISION && length <= STYXRPC_CELL_VERSIONED_MAX);
    }
    if (endpoint->held_record)
    {
        return 0;
    }
    return ((operation == STYXRPC_NAMED_HOLD_RECORD) && length && length <= STYXRPC_NAMED_MAX) ||
        (operation == STYXRPC_NAMED_STATS && !length && endpoint->registry->diagnostics_enabled) ||
        (operation == STYXRPC_CARRIER_RESERVE && length && length <= STYXRPC_NAMED_CARRIER_MAX) ||
        ((operation == STYXRPC_CARRIER_TAKE || operation == STYXRPC_CARRIER_DROP) &&
            length == STYXRPC_CARRIER_TICKET) ||
        (operation == STYXRPC_NAMED_OPEN_SRECORD && length > 1 && length <= STYXRPC_VFS_PATH_MAX) ||
        (operation == STYXRPC_CHANNEL_NEW && length == STYXRPC_CHANNEL_COUNT_BYTES) ||
        (operation == STYXRPC_CHANNEL_JOIN && length == STYXRPC_CHANNEL_TOKEN) ||
        (operation == STYXRPC_CELL_NEW && length && length <= STYXRPC_NAMED_MAX) ||
        (operation == STYXRPC_CELL_ATTACH && length == STYXRPC_CELL_TOKEN);
}


/* EN: Decode a complete request header and allocate the exact sized staging buffer.
 * RU: Разобрать полный заголовок и выделить буфер точной длины. */
static int begin_body(StyxRpcNamedEndpoint *endpoint)
{
    const unsigned char *header = endpoint->header;
    unsigned operation = header[0];
    size_t length = ((uint32_t)header[1] << 24) | ((uint32_t)header[2] << 16) |
        ((uint32_t)header[3] << 8) | header[4];
    if (!valid_body(endpoint, operation, length))
    {
        return 0;
    }
    endpoint->frame.length = length;
    endpoint->frame.body = length ? malloc(length) : NULL;
    return !length || endpoint->frame.body != NULL;
}
