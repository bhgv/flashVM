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

/* EN: Check complete graph framing, creator rotation, and exact CAS replay.
 * RU: Проверить полные кадры графов, замену создателем и точный повтор по CAS. */
static int authored_graph(StyxClient *owner, StyxClient *peer)
{
    /* EN: Complete FVMG scalar graphs; modified shares second's serial and has a fresh CRC.
     * RU: Полные FVMG-графы скаляров. У modified номер second и пересчитанная CRC. */
    const unsigned char first[] = {
        0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x46, 0x56, 0x4d, 0x47, 0x00, 0x00,
        0x00, 0x08, 0x00, 0x00, 0x00, 0x06, 0xfc, 0x0a, 0x00, 0xa8, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    const unsigned char second[] = {
        0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x46, 0x56, 0x4d, 0x47, 0x00, 0x00,
        0x00, 0x08, 0x00, 0x00, 0x00, 0x06, 0xc1, 0x6a, 0x29, 0x18, 0x02, 0x01, 0x00, 0x00, 0x00, 0x00
    };
    const unsigned char third[] = {
        0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x46, 0x56, 0x4d, 0x47, 0x00, 0x00,
        0x00, 0x08, 0x00, 0x00, 0x00, 0x06, 0xfc, 0x0a, 0x00, 0xa8, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    const unsigned char modified[] = {
        0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x46, 0x56, 0x4d, 0x47, 0x00, 0x00,
        0x00, 0x08, 0x00, 0x00, 0x00, 0x06, 0xfc, 0x0a, 0x00, 0xa8, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00
    };

    const unsigned char empty[] = {STYXRPC_NAMED_NULL};
    unsigned char token[STYXRPC_CELL_TOKEN];
    uint64_t serial = 0;
    StyxRpcNamedField graph = {NULL, 0};
    StyxRpcVfsFile *creator = NULL;
    if (!styxrpc_cell_graph(first, sizeof(first), &serial, &graph) || serial != 1 ||
        graph.size != sizeof(first) - STYXRPC_CELL_GRAPH_PREFIX ||
        styxrpc_cell_graph(first, sizeof(first) - 1, &serial, &graph) ||
        styxrpc_cell_create_until(owner, first, sizeof(first), token, &creator, NULL, NULL) != STYXRPC_IO_NOT_OPEN ||
        styxrpc_cell_create_typed_until(owner, STYXRPC_CELL_AUTHORED_GRAPH, empty, sizeof(empty),
            token, &creator, NULL, NULL) != STYXRPC_IO_OK)
    {
        styxrpc_vfs_close(creator, 0);
        return 0;
    }
    StyxRpcVfsFile *hold = styxrpc_cell_attach(peer, token);
    int applied = -1;
    int ok = hold && sample_is(peer, token, 1, (StyxRpcNamedField){empty, sizeof(empty)}) &&
        styxrpc_cell_write_until(peer, token, first, sizeof(first), NULL, NULL) != STYXRPC_IO_OK &&
        styxrpc_cell_set(creator, first, sizeof(first)) == STYXRPC_IO_OK &&
        sample_is(peer, token, 2, (StyxRpcNamedField){first, sizeof(first)}) &&
        styxrpc_cell_set(creator, second, sizeof(second)) == STYXRPC_IO_OK &&
        styxrpc_cell_commit_until(peer, token, 3, modified, sizeof(modified), &applied, NULL, NULL) != STYXRPC_IO_OK &&
        applied == -1 && sample_is(peer, token, 3, (StyxRpcNamedField){second, sizeof(second)}) &&
        styxrpc_cell_commit_until(peer, token, 2, first, sizeof(first), &applied, NULL, NULL) == STYXRPC_IO_OK &&
        !applied && styxrpc_cell_commit_until(peer, token, 3, first, sizeof(first), &applied, NULL, NULL) == STYXRPC_IO_OK &&
        applied == 1 && sample_is(owner, token, 4, (StyxRpcNamedField){first, sizeof(first)}) &&
        styxrpc_cell_set(creator, third, sizeof(third)) == STYXRPC_IO_OK &&
        styxrpc_cell_write_until(peer, token, first, sizeof(first), NULL, NULL) != STYXRPC_IO_OK &&
        sample_is(peer, token, 5, (StyxRpcNamedField){third, sizeof(third)});
    unsigned char proposal[sizeof(second) - STYXRPC_CELL_GRAPH_PREFIX + 1];
    proposal[0] = STYXRPC_NAMED_VALUE;
    memcpy(proposal + 1, second + STYXRPC_CELL_GRAPH_PREFIX, sizeof(proposal) - 1);
    uint64_t based_on;
    unsigned char *received = NULL;
    size_t received_size;
    StyxRpcVfsFile *blocked = styxrpc_cell_attach(peer, token);
    ok = ok && blocked &&
        styxrpc_cell_recv_offer(blocked, &based_on, &received, &received_size) != STYXRPC_IO_OK &&
        styxrpc_cell_offer(hold, 4, proposal, sizeof(proposal), &applied) == STYXRPC_IO_OK && !applied &&
        styxrpc_cell_offer(hold, 5, proposal, sizeof(proposal), &applied) == STYXRPC_IO_OK && applied &&
        styxrpc_cell_offer(hold, 5, proposal, sizeof(proposal), &applied) == STYXRPC_IO_OK && !applied &&
        sample_is(peer, token, 5, (StyxRpcNamedField){third, sizeof(third)}) &&
        styxrpc_cell_recv_offer(creator, &based_on, &received, &received_size) == STYXRPC_IO_OK &&
        based_on == 5 && received_size == sizeof(proposal) && !memcmp(received, proposal, received_size);
    styxrpc_vfs_close(blocked, 0);
    free(received);
    received = NULL;
    ok = ok && styxrpc_cell_recv_offer(creator, &based_on, &received, &received_size) == STYXRPC_IO_OK &&
        !based_on && !received && !received_size &&
        styxrpc_cell_set(hold, second, sizeof(second)) == STYXRPC_IO_OK &&
        styxrpc_cell_commit(creator, 5, empty, sizeof(empty), &applied) == STYXRPC_IO_OK && !applied &&
        styxrpc_cell_offer(hold, 6, proposal, sizeof(proposal), &applied) == STYXRPC_IO_OK && applied &&
        styxrpc_cell_commit(creator, 6, empty, sizeof(empty), &applied) == STYXRPC_IO_OK && applied &&
        styxrpc_cell_recv_offer(creator, &based_on, &received, &received_size) == STYXRPC_IO_OK &&
        !based_on && !received && !received_size &&
        styxrpc_cell_offer(hold, 7, proposal, sizeof(proposal), &applied) == STYXRPC_IO_OK && applied;
    free(received);
    styxrpc_vfs_close(creator, 0);
    ok = ok && styxrpc_cell_offer(hold, 7, proposal, sizeof(proposal), &applied) == STYXRPC_IO_OK && !applied &&
        styxrpc_cell_set(hold, second, sizeof(second)) == STYXRPC_IO_OK &&
        sample_is(peer, token, 8, (StyxRpcNamedField){second, sizeof(second)});
    styxrpc_vfs_close(hold, 0);
    StyxRpcVfsFile *stale = styxrpc_cell_attach(peer, token);
    styxrpc_vfs_close(stale, 0);
    return ok && !stale;
}
