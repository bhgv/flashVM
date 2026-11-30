/* Copyright (c) 2026 bhgv
 * EN: Pair-wide tickets for transfers of live cells on a copied byte carrier.
 * RU: Жетоны пары для передачи живых ячеек через копируемый байтовый канал.
 */


/* EN: Publish a ticket only after emission of its complete token reply.
 * RU: Опубликовать жетон после выдачи полного ответа. */
static void publish_ticket(StyxRpcNamedEndpoint *endpoint)
{
    if (endpoint->unpublished)
    {
        endpoint->unpublished->published = 1;
        endpoint->unpublished = NULL;
    }
}


/* EN: Retire a reservation whose token reply was abandoned. Requires the lock.
 * RU: Освободить резерв при прекращении выдачи жетона. Требуется блокировка. */
static void abandon_ticket(StyxRpcNamedEndpoint *endpoint)
{
    if (!endpoint->unpublished)
    {
        return;
    }
    StyxRpcNamedRegistry *registry = endpoint->registry;
    NamedCarrierTicket *ticket = endpoint->unpublished;
    NamedCarrierTicket **link = &registry->tickets;
    while (*link != ticket)
    {
        link = &(*link)->next;
    }
    *link = ticket->next;
    --registry->pending_tickets;
    release_frame(&registry->cells, &ticket->frame);
    free(ticket);
    endpoint->unpublished = NULL;
}


/* EN: Reserve and move the endpoint's frame into the issuer's bounded table.
 * Caller holds the registry lock. Publish the exact token only after all pins succeed.
 * RU: Передать кадр в ограниченную таблицу реестра под блокировкой.
 * Выдать жетон после получения всех удержаний. */
static int reserve_ticket(StyxRpcNamedEndpoint *endpoint)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    NamedFrame *frame = &endpoint->frame;
    FVM_SUnified view;
    if (registry->pending_tickets >= STYXRPC_CARRIER_PENDING || registry->ticket_serial == UINT64_MAX ||
        !registry->entropy || styxrpc_named_carrier_class(frame->body, frame->length) != 2 ||
        !styxrpc_named_srecord_read(frame->body, frame->length, &view))
    {
        return 0;
    }
    NamedCarrierTicket *ticket = calloc(1, sizeof(*ticket));
    unsigned char *reply = malloc(STYXRPC_CARRIER_TICKET);
    if (!ticket || !reply ||
        !registry->entropy(registry->entropy_state, ticket->token, STYXRPC_CELL_NONCE) ||
        !pin_record(&registry->cells, &view, &ticket->frame.pins, 1))
    {
        if (ticket)
        {
            styxrpc_cells_unpin(&registry->cells, &ticket->frame.pins);
        }
        free(ticket);
        free(reply);
        return 0;
    }
    uint64_t number = ++registry->ticket_serial;
    for (unsigned i = STYXRPC_CARRIER_TICKET; i > STYXRPC_CELL_NONCE; --i)
    {
        ticket->token[i - 1] = (unsigned char)number;
        number >>= 8;
    }
    ticket->frame.body = frame->body;
    ticket->frame.length = frame->length;
    ticket->next = registry->tickets;
    registry->tickets = ticket;
    endpoint->unpublished = ticket;
    ++registry->pending_tickets;
    memcpy(reply, ticket->token, STYXRPC_CARRIER_TICKET);
    frame->body = reply;
    frame->length = STYXRPC_CARRIER_TICKET;
    endpoint->ready = 1;
    return 1;
}


/* EN: Resolve a token exactly once and optionally give its leases to this fid.
 * A drop returns success if the claim has already been retired. Requires the lock.
 * RU: Погасить жетон один раз и при приёме передать аренды текущему fid.
 * Повторный сброс допустим. Требуется блокировка реестра. */
static int finish_ticket(StyxRpcNamedEndpoint *endpoint, int drop)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    NamedCarrierTicket **link = &registry->tickets;
    while (*link && memcmp((*link)->token, endpoint->frame.body, STYXRPC_CARRIER_TICKET))
    {
        link = &(*link)->next;
    }
    if (!*link || !(*link)->published)
    {
        return drop;
    }
    NamedCarrierTicket *ticket = *link;
    *link = ticket->next;
    --registry->pending_tickets;
    release_frame(&registry->cells, &endpoint->frame);
    if (drop)
    {
        release_frame(&registry->cells, &ticket->frame);
    }
    else
    {
        move_frame(&endpoint->frame, &ticket->frame);
        endpoint->ready = 1;
    }
    free(ticket);
    return 1;
}


/* EN: Serialize admission, redemption and explicit discard on this registry.
 * RU: Сериализовать резервирование, погашение и явный сброс в реестре. */
static int ticket_request(StyxRpcNamedEndpoint *endpoint)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    pthread_mutex_lock(&registry->lock);
    styxrpc_cells_unpin(&registry->cells, &endpoint->frame.pins);
    const unsigned operation = endpoint->header[0];
    int ok = operation == STYXRPC_CARRIER_RESERVE ? reserve_ticket(endpoint) :
        finish_ticket(endpoint, operation == STYXRPC_CARRIER_DROP);
    if (!ok || operation == STYXRPC_CARRIER_DROP)
    {
        release_frame(&registry->cells, &endpoint->frame);
    }
    pthread_mutex_unlock(&registry->lock);
    return ok;
}
