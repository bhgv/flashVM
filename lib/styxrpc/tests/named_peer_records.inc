/* Copyright (c) 2026 bhgv
 * EN: Exercise CRC framing and typed containers across both SDK mounts.
 * RU: Проверить CRC и типизированные контейнеры между двумя маунтами SDK.
 */


/* EN: A standalone provider refuses mismatched capacities and corrupt records, then
 * transfers an exact CRC-32C frame and keeps a buffered reference alive.
 * RU: Самостоятельный провайдер отклоняет несовпадение ёмкости и испорченный кадр,
 * передаёт точный кадр CRC-32C и удерживает ссылку в FIFO. */
static int srecord_port(StyxClient *sender, StyxClient *recipient)
{
    const char path[] = "/unified-fifo";
    const unsigned char value[] = {STYXRPC_NAMED_BOOLEAN, 1};
    unsigned char body[4096] = {0};
    unsigned char wire[sizeof(body) + FVM_SUNIFIED_OVERHEAD];
    unsigned char token[STYXRPC_CELL_TOKEN];
    StyxRpcVfsFile *writer = NULL, *reader = NULL, *bad = NULL, *wrong = NULL;
    StyxRpcVfsFile *owner = styxrpc_cell_create(sender, value, sizeof(value), token);
    size_t written, size;
    FVM_SUnified view;
    unsigned char *frame = NULL;
    int ok = owner &&
        styxrpc_named_open_srecord_until(sender, path, 2, &writer, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_srecord_until(recipient, path, 2, &reader, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_srecord_until(sender, path, 2, &bad, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_buffered_until(recipient, path, 3, &wrong, NULL, NULL) != STYXRPC_IO_OK &&
        !wrong && fvm_sunified_write(STYXRPC_SRECORD_BYTES, body, sizeof(body), wire, sizeof(wire), &written) == FVM_S_OK;
    if (ok)
    {
        wire[written - 1] ^= 1;
        ok = styxrpc_named_send(bad, wire, written) != STYXRPC_IO_OK;
        wire[written - 1] ^= 1;
    }
    styxrpc_vfs_close(bad, 0);
    styxrpc_vfs_close(wrong, 0);
    ok = ok && styxrpc_named_send(writer, wire, written) == STYXRPC_IO_OK &&
        styxrpc_named_recv(reader, &frame, &size) == STYXRPC_IO_OK &&
        size == written && !memcmp(frame, wire, size) &&
        styxrpc_named_srecord_read(frame, size, &view) && view.crc_width == 4;
    free(frame);
    frame = NULL;
    unsigned char child[FVM_SUNIFIED_OVERHEAD + STYXRPC_CELL_TOKEN];
    size_t child_size;
    ok = ok && fvm_sunified_write(STYXRPC_NAMED_CELL_REF, token, sizeof(token), child, sizeof(child),
        &child_size) == FVM_S_OK &&
        fvm_sunified_write(STYXRPC_SRECORD_SEQUENCE, child, child_size, wire, sizeof(wire), &written) == FVM_S_OK &&
        styxrpc_named_send(writer, wire, written) == STYXRPC_IO_OK;
    styxrpc_vfs_close(writer, 0);
    styxrpc_vfs_close(owner, 0);
    ok = ok && styxrpc_named_recv(reader, &frame, &size) == STYXRPC_IO_OK &&
        size == written && !memcmp(frame, wire, written) &&
        styxrpc_named_srecord_read(frame, size, &view) && view.tag == STYXRPC_SRECORD_SEQUENCE;
    FVM_SUnified leaf;
    ok = ok && fvm_sunified_read(view.body, view.body_size, STYXRPC_NAMED_MAX, &leaf) == FVM_S_OK &&
        leaf.tag == STYXRPC_NAMED_CELL_REF && leaf.body_size == sizeof(token);
    StyxRpcVfsFile *lease = ok ? styxrpc_cell_attach(recipient, leaf.body) : NULL;
    free(frame);
    styxrpc_vfs_close(reader, 0);
    frame = NULL;
    ok = ok && lease && styxrpc_cell_get(lease, &frame, &size) == STYXRPC_IO_OK &&
        size == sizeof(value) && !memcmp(frame, value, size);
    free(frame);
    styxrpc_vfs_close(lease, 0);
    return ok;
}


/* EN: Round-trip a vector through the nested profile and reject one child
 * with a bad CRC even if the enclosing record's CRC is valid.
 * RU: Передать вектор во вложенном профиле и отклонить неверную CRC поля
 * даже при правильной CRC внешней записи. */
static int container_port(StyxClient *sender, StyxClient *recipient)
{
    const char path[] = "/typed-records";
    const unsigned char text[] = {STYXRPC_NAMED_TEXT, 'V'};
    const unsigned char boolean[] = {STYXRPC_NAMED_BOOLEAN, 1};
    const StyxRpcNamedField fields[] = {{text, sizeof(text)}, {boolean, sizeof(boolean)}};
    unsigned char legacy[64], corrupt[64], body[64];
    unsigned char *wire = NULL, *got = NULL, *decoded = NULL;
    size_t source_size, wire_size, corrupt_size, size, decoded_size;
    StyxRpcVfsFile *writer = NULL, *reader = NULL, *wrong = NULL, *bad = NULL;
    FVM_SUnified outer;
    int ok = styxrpc_named_open_srecord_until(sender, path, 1, &writer, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_srecord_until(recipient, path, 1, &reader, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_srecord_until(recipient, path, 2, &wrong, NULL, NULL) != STYXRPC_IO_OK &&
        styxrpc_named_open_srecord_until(sender, path, 1, &bad, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_vector_write(fields, 2, legacy, sizeof(legacy), &source_size) &&
        styxrpc_named_srecord_pack_container(legacy, source_size, &wire, &wire_size) &&
        styxrpc_named_srecord_read(wire, wire_size, &outer) && outer.tag == STYXRPC_SRECORD_VECTOR &&
        outer.body_size && outer.body_size <= sizeof(body);
    if (ok)
    {
        memcpy(body, outer.body, outer.body_size);
        body[outer.body_size - 1U] ^= 1;
        FVM_SUnified opaque;
        ok = fvm_sunified_write(outer.tag, body, outer.body_size, corrupt, sizeof(corrupt), &corrupt_size) == FVM_S_OK &&
            fvm_sunified_read(corrupt, corrupt_size, sizeof(corrupt), &opaque) == FVM_S_OK &&
            !styxrpc_named_srecord_read(corrupt, corrupt_size, &opaque) &&
            styxrpc_named_send(bad, corrupt, corrupt_size) != STYXRPC_IO_OK;
    }
    ok = ok && styxrpc_named_send(writer, wire, wire_size) == STYXRPC_IO_OK &&
        styxrpc_named_recv(reader, &got, &size) == STYXRPC_IO_OK &&
        size == wire_size && !memcmp(got, wire, size) &&
        styxrpc_named_srecord_unpack_container(got, size, &decoded, &decoded_size) &&
        decoded_size == source_size && !memcmp(decoded, legacy, source_size);
    free(decoded);
    free(got);
    free(wire);
    styxrpc_vfs_close(bad, 0);
    styxrpc_vfs_close(wrong, 0);
    styxrpc_vfs_close(reader, 0);
    styxrpc_vfs_close(writer, 0);
    return ok;
}
