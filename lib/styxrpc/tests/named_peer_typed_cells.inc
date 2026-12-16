/* Copyright (c) 2026 bhgv
 * EN: Check declared cell admission over the real SDK's two named-service clients.
 * RU: Проверять объявленный тип ячейки через два штатных клиента SDK.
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


/* EN: Check type rejection, revision preservation and successful SET and COMMIT across mounts.
 * RU: Проверить отказ по типу, сохранение ревизии и успешные SET и COMMIT между подключениями. */
static int primitive_cell(StyxClient *owner, StyxClient *peer, unsigned type, StyxRpcNamedField initial,
    StyxRpcNamedField assigned, StyxRpcNamedField invalid)
{
    unsigned char token[STYXRPC_CELL_TOKEN];
    StyxRpcVfsFile *cell = NULL;
    if (styxrpc_cell_create_typed_until(owner, type, initial.bytes, initial.size, token, &cell, NULL, NULL) != STYXRPC_IO_OK)
    {
        return 0;
    }
    int applied = -1;
    int ok = styxrpc_cell_write_until(peer, token, invalid.bytes, invalid.size, NULL, NULL) != STYXRPC_IO_OK &&
        styxrpc_cell_commit_until(peer, token, 1, invalid.bytes, invalid.size, &applied, NULL, NULL) != STYXRPC_IO_OK &&
        applied == -1 && sample_is(peer, token, 1, initial) &&
        styxrpc_cell_write_until(peer, token, assigned.bytes, assigned.size, NULL, NULL) == STYXRPC_IO_OK &&
        sample_is(owner, token, 2, assigned) &&
        styxrpc_cell_commit_until(peer, token, 2, initial.bytes, initial.size, &applied, NULL, NULL) == STYXRPC_IO_OK &&
        applied == 1 && sample_is(owner, token, 3, initial);
    styxrpc_vfs_close(cell, 0);
    StyxRpcVfsFile *stale = styxrpc_cell_attach(peer, token);
    styxrpc_vfs_close(stale, 0);
    return ok && !stale;
}


/* EN: Exercise each primitive type with manually encoded normal and rejected frames.
 * RU: Проверить каждый примитивный тип с вручную закодированными верным и отклоняемым кадрами. */
static int primitive_cells(StyxClient *owner, StyxClient *peer)
{
    const unsigned char no[] = {STYXRPC_NAMED_BOOLEAN, 0};
    const unsigned char yes[] = {STYXRPC_NAMED_BOOLEAN, 1};
    const unsigned char null_frame[] = {STYXRPC_NAMED_NULL};
    const unsigned char text[] = {STYXRPC_NAMED_TEXT, 't'};
    const unsigned char zero[] = {STYXRPC_NAMED_NUMBER, 0, 0, 0, 0, 0, 0, 0, 0};
    const unsigned char frac[] = {STYXRPC_NAMED_NUMBER, 0x3f, 0xf4, 0, 0, 0, 0, 0, 0};
    const unsigned char int_min[] = {STYXRPC_NAMED_NUMBER, 0xc1, 0xe0, 0, 0, 0, 0, 0, 0};
    const unsigned char uint_max[] = {STYXRPC_NAMED_NUMBER, 0x41, 0xef, 0xff, 0xff, 0xff, 0xe0, 0, 0};
    const unsigned char uint_over[] = {STYXRPC_NAMED_NUMBER, 0x41, 0xf0, 0, 0, 0, 0, 0, 0};
    const StyxRpcNamedField empty = {null_frame, sizeof(null_frame)}, name = {text, sizeof(text)};
    const StyxRpcNamedField number = {zero, sizeof(zero)}, fraction = {frac, sizeof(frac)};
    const StyxRpcNamedField signed_min = {int_min, sizeof(int_min)}, unsigned_max = {uint_max, sizeof(uint_max)};
    const StyxRpcNamedField overflow = {uint_over, sizeof(uint_over)};
    const StyxRpcNamedField disabled = {no, sizeof(no)}, enabled = {yes, sizeof(yes)};
    return primitive_cell(owner, peer, STYXRPC_CELL_BOOLEAN, disabled, enabled, number) &&
        primitive_cell(owner, peer, STYXRPC_CELL_NUMBER, number, fraction, empty) &&
        primitive_cell(owner, peer, STYXRPC_CELL_INT32, number, signed_min, fraction) &&
        primitive_cell(owner, peer, STYXRPC_CELL_INT32, signed_min, number, unsigned_max) &&
        primitive_cell(owner, peer, STYXRPC_CELL_UINT32, number, unsigned_max, signed_min) &&
        primitive_cell(owner, peer, STYXRPC_CELL_UINT32, unsigned_max, number, overflow) &&
        primitive_cell(owner, peer, STYXRPC_CELL_STRING, empty, name, number);
}
