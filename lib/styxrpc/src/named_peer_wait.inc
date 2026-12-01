/* Copyright (c) 2026 bhgv
 * EN: Complete parked named reply prefixes on the owning Styx dispatcher.
 * RU: Завершать отложенные чтения префикса ответа у владельца Styx.
 */


/* EN: Retire one request from response, flush, clunk or disconnect.
 * RU: Снять запрос при ответе, flush, clunk или обрыве связи. */
static void release_read(void *state)
{
    NamedPeerFile *file = state;
    styxrpc_named_unlisten(file->endpoint, !file->responding);
    NamedPeerFile **link = &file->owner->waiting;
    while (*link != file)
    {
        link = &(*link)->next;
    }
    *link = file->next;
    file->next = NULL;
    styxreadfree(file->read);
    file->read = NULL;
    styxphywakefree(file->wake);
    file->wake = NULL;
    file->responding = 0;
}


/* EN: Wake the dispatcher without entering it from the pairing thread.
 * RU: Разбудить диспетчер без входа в него из потока сопоставления. */
static void signal_read(void *wake)
{
    styxphywake(wake);
}


/* EN: Park the current Tread, borrowing file through the request's release.
 * RU: Отложить текущий Tread, удерживая file до освобождения запроса. */
static int defer_reply(NamedPeerFile *file)
{
    Styxserver *wire = styxrpc_server_wire(file->owner->server);
    file->wake = styxphywakepin(wire);
    if (file->wake)
    {
        file->read = styxdeferread(wire, file, release_read);
    }
    if (!file->read)
    {
        styxphywakefree(file->wake);
        file->wake = NULL;
        styxrpc_named_unlisten(file->endpoint, 1);
        return 0;
    }
    file->next = file->owner->waiting;
    file->owner->waiting = file;
    styxrpc_named_listen(file->endpoint, signal_read, file->wake);
    return 1;
}


/* EN: Answer ready first-fragment reads within available wire credit.
 * Longer bodies remain available on the same fid at their ordinary offsets.
 * RU: Ответить готовым префиксом в пределах кредита транспорта. Длинное
 * тело останется доступно на том же fid на обычных смещениях. */
static void resume_replies(NamedPeerOwner *owner)
{
    Styxserver *wire = styxrpc_server_wire(owner->server);
    NamedPeerFile *file = owner->waiting;
    while (file && styxphyspace(wire))
    {
        NamedPeerFile *next = file->next;
        unsigned char header[STYXRPC_NAMED_REPLY];
        ulong limit = styxreadlimit(file->read);
        size_t used;
        int valid = styxrpc_named_reply(file->endpoint, 0, header,
            limit < sizeof(header) ? limit : sizeof(header), &used);
        if (!valid || used)
        {
            file->responding = 1;
            styxreadreply(file->read, header, used, valid ? nil : Ebadarg);
        }
        file = next;
    }
}
