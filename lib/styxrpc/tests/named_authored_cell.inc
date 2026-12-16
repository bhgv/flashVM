/* Copyright (c) 2026 bhgv
 * EN: Check authored-cell authority against a registry over the public C SDK.
 * RU: Проверить право записи в классовую ячейку реестра через открытый SDK C.
 */


/* EN: Match an owned sample from client to the expected revision and borrowed frame.
 * RU: Сверить полученный от client снимок с ревизией и заимствованным кадром. */
static int sample_is(StyxClient *client, const unsigned char *token, uint64_t expected, StyxRpcNamedField value)
{
    unsigned char *frame = NULL;
    size_t size;
    uint64_t revision;
    int ok = styxrpc_cell_sample_until(client, token, &revision, &frame, &size, NULL, NULL) == STYXRPC_IO_OK &&
        revision == expected && size == value.size && !memcmp(frame, value.bytes, size);
    free(frame);
    return ok;
}


/* EN: Confirm creator-only publication, atomic remote clearing and independent leases.
 * RU: Проверить право публикации создателя, атомарное удалённое обнуление и независимые аренды. */
static int authored_cell(StyxClient *owner, StyxClient *peer)
{
    const unsigned char first[] = "\x04" "0000000000000001";
    const unsigned char next[] = "\x04" "0000000000000002";
    const unsigned char invalid[] = "\x04" "0000000000000000";
    const unsigned char empty[] = {STYXRPC_NAMED_NULL};
    StyxRpcNamedField value = {first, sizeof(first) - 1U};
    const StyxRpcNamedField replaced = {next, sizeof(next) - 1U};
    const StyxRpcNamedField cleared = {empty, sizeof(empty)};
    unsigned char token[STYXRPC_CELL_TOKEN];
    StyxRpcVfsFile *creator = NULL;
    if (styxrpc_cell_create_typed_until(owner, STYXRPC_CELL_AUTHORED, invalid, sizeof(invalid) - 1U,
            token, &creator, NULL, NULL) != STYXRPC_IO_NOT_OPEN ||
        styxrpc_cell_create_typed_until(owner, STYXRPC_CELL_AUTHORED, first, value.size,
            token, &creator, NULL, NULL) != STYXRPC_IO_OK)
    {
        styxrpc_vfs_close(creator, 0);
        return 0;
    }
    StyxRpcVfsFile *hold = styxrpc_cell_attach(peer, token);
    int applied = -1;
    int ok = hold && sample_is(peer, token, 1, value) &&
        styxrpc_cell_write_until(owner, token, next, replaced.size, NULL, NULL) != STYXRPC_IO_OK &&
        styxrpc_cell_write_until(peer, token, first, value.size, NULL, NULL) != STYXRPC_IO_OK &&
        styxrpc_cell_commit_until(peer, token, 1, next, replaced.size, &applied, NULL, NULL) != STYXRPC_IO_OK &&
        applied == -1 && sample_is(peer, token, 1, value) &&
        styxrpc_cell_set(creator, next, replaced.size) == STYXRPC_IO_OK && sample_is(peer, token, 2, replaced) &&
        styxrpc_cell_commit_until(peer, token, 1, empty, sizeof(empty), &applied, NULL, NULL) == STYXRPC_IO_OK &&
        !applied && sample_is(owner, token, 2, replaced) &&
        styxrpc_cell_commit_until(peer, token, 2, empty, sizeof(empty), &applied, NULL, NULL) == STYXRPC_IO_OK &&
        applied == 1 && sample_is(owner, token, 3, cleared);
    styxrpc_vfs_close(creator, 0);
    ok = ok && sample_is(peer, token, 3, cleared);
    styxrpc_vfs_close(hold, 0);
    StyxRpcVfsFile *stale = styxrpc_cell_attach(peer, token);
    styxrpc_vfs_close(stale, 0);
    return ok && !stale;
}
