/* Copyright (c) 2026 bhgv
 * EN: Read the host-owned transport queue and opt-in profiling counters.
 * RU: Читать очередь транспорта и включаемые счётчики хостового сервера.
 */


/* EN/RU: See serve.h. / См. serve.h. */
int styxrpc_server_state(StyxRpcServer *server, StyxRpcServerState *state)
{
    if (!server || !state)
    {
        return 0;
    }
    size_t count = 0;
    for (const Client *client = server->wire.clients; client; client = client->next)
    {
        ++count;
    }
    *state = (StyxRpcServerState){.clients = count, .reply_bytes = styxphypending(&server->wire),
        .free_slots = styxphyspace(&server->wire), .pending_io = server->io_count};
    return 1;
}


/* EN/RU: See diagnostics.h. / См. diagnostics.h. */
int styxrpc_server_diagnostics_enable(StyxRpcServer *server)
{
    if (!server || server->started)
    {
        return 0;
    }
    server->diagnostics_enabled = 1;
    return 1;
}


/* EN/RU: See diagnostics.h. / См. diagnostics.h. */
int styxrpc_server_diagnostics_read(StyxRpcServer *server, StyxRpcServerDiagnostics *out)
{
    if (!server || !out || !server->diagnostics_enabled)
    {
        return 0;
    }
    StyxRpcServerDiagnostics snapshot = server->diagnostics;
    if (!styxrpc_server_state(server, &snapshot.state))
    {
        return 0;
    }
    *out = snapshot;
    return 1;
}
