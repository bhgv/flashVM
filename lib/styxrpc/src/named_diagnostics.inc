/* Copyright (c) 2026 bhgv
 * EN: Observe named-channel rendezvous and live leases under existing registry locks.
 * RU: Наблюдать встречи каналов и живые аренды под существующими замками реестра.
 */
#include "diagnostic_timing.inc"


/* EN: Record a command's submission or later rejection from outside registry locks.
 * RU: Учесть поданную команду или её последующий отказ вне замков реестра. */
static void diagnostic_request(StyxRpcNamedRegistry *registry, int rejected)
{
    if (registry->diagnostics_enabled)
    {
        pthread_mutex_lock(&registry->lock);
        StyxRpcNamedDiagnostics *profile = &registry->diagnostics;
        diagnostic_add(rejected ? &profile->rejected : &profile->requests, 1);
        pthread_mutex_unlock(&registry->lock);
    }
}


/* EN: Count the transfer that just became ready, still under the operation lock.
 * RU: Учесть только что готовую передачу под замком операций. */
static void diagnostic_transfer(StyxRpcNamedEndpoint *endpoint, int sending, size_t size)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    if (registry->diagnostics_enabled)
    {
        StyxRpcNamedDiagnostics *profile = &registry->diagnostics;
        if (sending)
        {
            diagnostic_add(&profile->sends, 1);
            diagnostic_add(&profile->sent_bytes, size);
            diagnostic_finish(&profile->send_wait, endpoint->wait_since);
        }
        else
        {
            diagnostic_add(&profile->receives, 1);
            diagnostic_add(&profile->received_bytes, size);
            diagnostic_finish(&profile->recv_wait, endpoint->wait_since);
        }
        endpoint->wait_since = 0;
    }
}


/* EN/RU: See diagnostics.h. / См. diagnostics.h. */
int styxrpc_named_diagnostics_enable(StyxRpcNamedRegistry *registry)
{
    if (!registry)
    {
        return 0;
    }
    registry->diagnostics_enabled = 1;
    return 1;
}


/* EN/RU: See diagnostics.h. / См. diagnostics.h. */
int styxrpc_named_diagnostics_read(StyxRpcNamedRegistry *registry, StyxRpcNamedDiagnostics *out)
{
    if (!registry || !out || !registry->diagnostics_enabled)
    {
        return 0;
    }
    pthread_mutex_lock(&registry->names_lock);
    pthread_mutex_lock(&registry->lock);
    StyxRpcNamedDiagnostics snapshot = registry->diagnostics;
    for (const NamedChannel *channel = registry->names; channel; channel = channel->next)
    {
        snapshot.names += channel->path[0] != 0;
        snapshot.participants += channel->participants;
        snapshot.queued_frames += channel->count;
        for (const StyxRpcNamedEndpoint *waiter = channel->head; waiter; waiter = waiter->next)
        {
            if (waiter->pending == STYXRPC_NAMED_WRITE)
            {
                ++snapshot.waiting_senders;
            }
            else
            {
                ++snapshot.waiting_receivers;
            }
        }
    }
    styxrpc_cells_diagnostics(&registry->cells, &snapshot.cells, &snapshot.cell_holds);
    snapshot.carrier_tickets = registry->pending_tickets;
    pthread_mutex_unlock(&registry->lock);
    pthread_mutex_unlock(&registry->names_lock);
    *out = snapshot;
    return 1;
}
