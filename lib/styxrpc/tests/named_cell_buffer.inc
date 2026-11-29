/* Copyright (c) 2026 bhgv
 * EN: Verify named FIFO retention across writer close, refill and final retirement.
 * RU: Проверка удержания в FIFO при закрытии писателя, пополнении и освобождении.
 */


/* EN: Open an endpoint on the supplied short path with an exact slot count.
 * RU: Открыть участника по заданному короткому пути с точным числом слотов. */
static int buffer_open(StyxRpcNamedEndpoint *endpoint, const char *path, unsigned slots)
{
    unsigned char body[64];
    size_t length = strlen(path);
    if (length >= sizeof(body) - 1)
    {
        return 0;
    }
    body[0] = (unsigned char)slots;
    memcpy(body + 1, path, length);
    return request(endpoint, STYXRPC_NAMED_OPEN_BUFFERED, body, length + 1);
}


/* EN: One accepted reference outlives its issuer and writer; waiting writers
 * refill in order, clunk removes an unaccepted frame, and lease survives recv.
 * RU: Принятая ссылка переживает владельца и писателя. Очередь пополняется по
 * порядку, clunk снимает ожидающий кадр, после recv аренда сохраняется. */
static int check_buffered_fifo(StyxRpcNamedRegistry *registry)
{
    const char path[] = "/fifo";
    const unsigned char initial[] = {STYXRPC_NAMED_TEXT, 'a'};
    const unsigned char second[] = {STYXRPC_NAMED_TEXT, 'b'};
    const unsigned char third[] = {STYXRPC_NAMED_TEXT, 'c'};
    unsigned char descriptor[1 + STYXRPC_CELL_TOKEN] = {STYXRPC_NAMED_CELL_REF};
    unsigned char pending_descriptor[sizeof(descriptor)] = {STYXRPC_NAMED_CELL_REF};
    unsigned char frame[sizeof(descriptor)];
    size_t waiting = 1;
    StyxRpcNamedEndpoint *source = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *pending_source = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *pending_stale = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *writer = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *refill = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *reader = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *cancel = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *last = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *mismatch = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *lease = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *stale = styxrpc_named_endpoint(registry);
    int ok = request(source, STYXRPC_CELL_NEW, initial, sizeof(initial)) &&
        response(source, descriptor + 1, STYXRPC_CELL_TOKEN) &&
        request(pending_source, STYXRPC_CELL_NEW, initial, sizeof(initial)) &&
        response(pending_source, pending_descriptor + 1, STYXRPC_CELL_TOKEN) && pending_stale &&
        buffer_open(writer, path, 1) && buffer_open(reader, path, 1) &&
        buffer_open(refill, path, 1) && buffer_open(cancel, path, 1) && buffer_open(last, path, 1) &&
        mismatch && !buffer_open(mismatch, path, 2) &&
        request(writer, STYXRPC_NAMED_WRITE, descriptor, sizeof(descriptor)) && response(writer, NULL, 0) &&
        request(refill, STYXRPC_NAMED_WRITE, second, sizeof(second)) &&
        request(cancel, STYXRPC_NAMED_WRITE, pending_descriptor, sizeof(pending_descriptor)) &&
        request(last, STYXRPC_NAMED_WRITE, third, sizeof(third)) &&
        styxrpc_named_reply(refill, 0, frame, sizeof(frame), &waiting) && !waiting;
    styxrpc_named_retire(source);
    styxrpc_named_retire(writer);
    styxrpc_named_retire(pending_source);
    styxrpc_named_retire(cancel);
    ok = ok && !request(pending_stale, STYXRPC_CELL_ATTACH, pending_descriptor + 1, STYXRPC_CELL_TOKEN) && request(reader, STYXRPC_NAMED_READ, NULL, 0) &&
        response(reader, frame, sizeof(frame)) && !memcmp(frame, descriptor, sizeof(frame)) &&
        request(lease, STYXRPC_CELL_ATTACH, frame + 1, STYXRPC_CELL_TOKEN) &&
        response(refill, NULL, 0) &&
        styxrpc_named_reply(last, 0, frame, sizeof(frame), &waiting) && !waiting &&
        request(reader, STYXRPC_NAMED_READ, NULL, 0) && response(reader, frame, sizeof(second)) &&
        !memcmp(frame, second, sizeof(second)) && response(last, NULL, 0) &&
        request(reader, STYXRPC_NAMED_READ, NULL, 0) && response(reader, frame, sizeof(third)) &&
        !memcmp(frame, third, sizeof(third));
    styxrpc_named_retire(refill);
    styxrpc_named_retire(last);
    styxrpc_named_retire(mismatch);
    styxrpc_named_retire(reader);
    ok = ok && request(lease, STYXRPC_CELL_GET, NULL, 0) &&
        response(lease, frame, sizeof(initial)) && !memcmp(frame, initial, sizeof(initial));
    styxrpc_named_retire(lease);
    ok = ok && stale && !request(stale, STYXRPC_CELL_ATTACH, descriptor + 1, STYXRPC_CELL_TOKEN);
    styxrpc_named_retire(stale);
    styxrpc_named_retire(pending_stale);
    return ok;
}


/* EN: Closing the final participant discards unread pins and permits a fresh
 * enrollment at another capacity. Validate the range at server admission.
 * RU: Последний участник освобождает непрочитанные ссылки и разрешает открытие
 * с новой ёмкостью. Проверить допустимость диапазона при допуске сервером. */
static int check_buffered_discard(StyxRpcNamedRegistry *registry)
{
    const char path[] = "/abandon";
    const unsigned char initial[] = {STYXRPC_NAMED_BOOLEAN, 1};
    unsigned char descriptor[1 + STYXRPC_CELL_TOKEN] = {STYXRPC_NAMED_CELL_REF};
    StyxRpcNamedEndpoint *source = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *writer = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *fresh = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *stale = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *invalid = styxrpc_named_endpoint(registry);
    int ok = request(source, STYXRPC_CELL_NEW, initial, sizeof(initial)) &&
        response(source, descriptor + 1, STYXRPC_CELL_TOKEN) &&
        invalid && !buffer_open(invalid, path, STYXRPC_NAMED_SLOTS + 1) &&
        buffer_open(writer, path, 2) &&
        request(writer, STYXRPC_NAMED_WRITE, descriptor, sizeof(descriptor)) && response(writer, NULL, 0);
    styxrpc_named_retire(source);
    styxrpc_named_retire(writer);
    ok = ok && buffer_open(fresh, path, STYXRPC_NAMED_SLOTS) &&
        stale && !request(stale, STYXRPC_CELL_ATTACH, descriptor + 1, STYXRPC_CELL_TOKEN);
    styxrpc_named_retire(fresh);
    styxrpc_named_retire(stale);
    styxrpc_named_retire(invalid);
    return ok;
}
