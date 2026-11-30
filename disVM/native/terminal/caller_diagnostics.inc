/* Copyright (c) 2026 bhgv
 * EN: Profile the native reverse Styx dispatcher while preserving normal service order.
 * RU: Профилировать нативный встречный диспетчер Styx с сохранением порядка обслуживания.
 */
#include "styxrpc/diagnostics.h"
#include "diagnostic_timing.inc"
#include <inttypes.h>
#include <stdio.h>


/* EN: Wait and dispatch one native turn; time each stage when profile is supplied.
 * Return zero on carrier closure or dispatch failure.
 * RU: Дождаться и обработать один нативный такт, измеряя этапы при заданном profile.
 * Вернуть ноль при закрытии транспорта или ошибке диспетчеризации. */
static int caller_step(StyxCallerServer *server, StyxRpcServerDiagnostics *profile)
{
    uint64_t started = profile ? diagnostic_now() : 0;
    int ready = !styxwait(&server->server);
    if (profile)
    {
        diagnostic_add(&profile->turns, 1);
        diagnostic_finish(&profile->waiting, started);
    }
    if (!ready)
    {
        return 0;
    }
    started = profile ? diagnostic_now() : 0;
    ready = !styxprocess(&server->server);
    if (profile)
    {
        diagnostic_finish(&profile->dispatch, started);
    }
    if (!ready)
    {
        return 0;
    }
    started = profile ? diagnostic_now() : 0;
    styxcaller_finish_io(server, 0);
    for (size_t i = 0; i < STYX_CALLER_SLOTS; ++i)
    {
        CallerNodes *cache = &server->cache[i];
        if (cache->count && styxcallerscopefind(&server->scopes, 0, cache->generation, NULL) < 0)
        {
            clear(cache);
        }
    }
    if (profile)
    {
        diagnostic_finish(&profile->owner_io, started);
    }
    return 1;
}


/* EN: Emit the owner's final local durations in the common host report format.
 * RU: Выдать итоговые локальные длительности владельца в общем формате отчёта. */
static void caller_report(const StyxRpcServerDiagnostics *stats)
{
    fprintf(stderr, "NATIVESTYXRPC_SERVER engine=disvm turns=%" PRIu64
        " wait_samples=%" PRIu64 " wait_ns=%" PRIu64 " wait_max_ns=%" PRIu64
        " dispatch_samples=%" PRIu64 " dispatch_ns=%" PRIu64 " dispatch_max_ns=%" PRIu64
        " owner_io_samples=%" PRIu64 " owner_io_ns=%" PRIu64 " owner_io_max_ns=%" PRIu64 "\n",
        stats->turns, stats->waiting.samples, stats->waiting.total_ns, stats->waiting.max_ns,
        stats->dispatch.samples, stats->dispatch.total_ns, stats->dispatch.max_ns,
        stats->owner_io.samples, stats->owner_io.total_ns, stats->owner_io.max_ns);
}
