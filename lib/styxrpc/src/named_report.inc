/* Copyright (c) 2026 bhgv
 * EN: Provide a detached report of the running registry through its control fid.
 * RU: Выдавать независимый отчёт работающего реестра через управляющий fid.
 */
#include <inttypes.h>
#include <stdio.h>

#define REPORT_LIMIT 1024U /* Bounds one full line of unsigned counters. */


/* EN: Capture one enabled registry after command admission. Publish a counted
 * reply owned by endpoint. Snapshot locks are released before formatting.
 * RU: Снять включённый реестр после допуска команды. Выдать ответ во владение
 * endpoint. Освободить блокировки снимка до форматирования. */
static int report_registry(StyxRpcNamedEndpoint *endpoint)
{
    StyxRpcNamedDiagnostics stats;
    if (!styxrpc_named_diagnostics_read(endpoint->registry, &stats))
    {
        return 0;
    }
    char *report = malloc(REPORT_LIMIT);
    if (!report)
    {
        return 0;
    }
    int length = snprintf(report, REPORT_LIMIT,
        "NATIVESTYXRPC_NAMED engine=registry names=%" PRIu64 " participants=%" PRIu64
        " queued_frames=%" PRIu64 " waiting_senders=%" PRIu64 " waiting_receivers=%" PRIu64
        " cells=%" PRIu64 " cell_holds=%" PRIu64 " carrier_tickets=%" PRIu64
        " requests=%" PRIu64 " rejected=%" PRIu64 " sends=%" PRIu64 " receives=%" PRIu64
        " sent_bytes=%" PRIu64 " received_bytes=%" PRIu64 " abandoned=%" PRIu64
        " send_wait_samples=%" PRIu64 " send_wait_ns=%" PRIu64 " send_wait_max_ns=%" PRIu64
        " recv_wait_samples=%" PRIu64 " recv_wait_ns=%" PRIu64 " recv_wait_max_ns=%" PRIu64 "\n",
        (uint64_t)stats.names, (uint64_t)stats.participants, (uint64_t)stats.queued_frames,
        (uint64_t)stats.waiting_senders, (uint64_t)stats.waiting_receivers, (uint64_t)stats.cells,
        (uint64_t)stats.cell_holds, (uint64_t)stats.carrier_tickets, stats.requests, stats.rejected,
        stats.sends, stats.receives, stats.sent_bytes, stats.received_bytes, stats.abandoned,
        stats.send_wait.samples, stats.send_wait.total_ns, stats.send_wait.max_ns,
        stats.recv_wait.samples, stats.recv_wait.total_ns, stats.recv_wait.max_ns);
    if (length <= 0 || (size_t)length >= REPORT_LIMIT)
    {
        free(report);
        return 0;
    }
    pthread_mutex_lock(&endpoint->registry->lock);
    endpoint->frame.body = (unsigned char *)report;
    endpoint->frame.length = (size_t)length;
    endpoint->ready = 1;
    pthread_mutex_unlock(&endpoint->registry->lock);
    return 1;
}
