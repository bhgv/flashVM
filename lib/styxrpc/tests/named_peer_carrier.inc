/* Copyright (c) 2026 bhgv
 * EN: Verify carrier transfer/cancellation on a real same-registry pair.
 * RU: Проверка передачи и отмены носителя на реальной паре с общим реестром.
 */


/* EN: Create a source, reserve its wire record and retire that original lease.
 * RU: Создать источник, зарезервировать его запись и закрыть исходную аренду. */
static int reserve_cell(StyxClient *issuer, unsigned char *identity, unsigned char *ticket,
    unsigned char *wire, size_t capacity, size_t *size)
{
    const unsigned char initial[] = {STYXRPC_NAMED_TEXT, 'v'};
    StyxRpcVfsFile *source = styxrpc_cell_create(issuer, initial, sizeof(initial), identity);
    int ok = source &&
        fvm_sunified_write(STYXRPC_NAMED_CELL_REF, identity, STYXRPC_CELL_TOKEN,
            wire, capacity, size) == FVM_S_OK &&
        styxrpc_carrier_reserve_until(issuer, wire, *size, ticket, NULL, NULL) == STYXRPC_IO_OK;
    styxrpc_vfs_close(source, 0);
    return ok;
}


/* EN: Redeem only once, then retain the adopted cell after closing the claim fid.
 * Also verify idempotent discard leaves no reference to a second cell.
 * RU: Погасить жетон один раз и удержать ячейку после закрытия fid приёма.
 * Проверить, что повторный сброс не оставляет аренду другой ячейки. */
static int carrier_handoff(StyxClient *sender, StyxClient *recipient)
{
    unsigned char identity[STYXRPC_CELL_TOKEN], ticket[STYXRPC_CARRIER_TICKET];
    unsigned char wire[STYXRPC_CELL_TOKEN + FVM_SUNIFIED_OVERHEAD];
    size_t size, received_size;
    unsigned char *received = NULL;
    StyxRpcVfsFile *claim = NULL, *replayed = NULL;
    int ok = reserve_cell(sender, identity, ticket, wire, sizeof(wire), &size) &&
        styxrpc_carrier_take_until(recipient, ticket, &received, &received_size, &claim, NULL, NULL) == STYXRPC_IO_OK &&
        received_size == size && !memcmp(received, wire, size);
    free(received);
    received = NULL;
    ok = ok && styxrpc_carrier_take_until(sender, ticket, &received, &received_size, &replayed, NULL, NULL) != STYXRPC_IO_OK &&
        !replayed && !received;
    free(received);
    received = NULL;
    StyxRpcVfsFile *held = ok ? styxrpc_cell_attach(recipient, identity) : NULL;
    styxrpc_vfs_close(claim, 0);
    styxrpc_vfs_close(replayed, 0);
    ok = ok && held && styxrpc_cell_get(held, &received, &received_size) == STYXRPC_IO_OK &&
        received_size == 2 && received[0] == STYXRPC_NAMED_TEXT && received[1] == 'v';
    free(received);
    styxrpc_vfs_close(held, 0);
    ok = ok && reserve_cell(sender, identity, ticket, wire, sizeof(wire), &size) &&
        styxrpc_carrier_drop(recipient, ticket) == STYXRPC_IO_OK &&
        styxrpc_carrier_drop(sender, ticket) == STYXRPC_IO_OK;
    held = ok ? styxrpc_cell_attach(recipient, identity) : NULL;
    ok = ok && !held;
    styxrpc_vfs_close(held, 0);
    return ok;
}
