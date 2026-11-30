/* Copyright (c) 2026 bhgv
 * EN: Emit one detached report for each measured call on the calling side.
 * RU: Выдать отдельный отчёт о каждом измеренном вызове на стороне клиента.
 */
#define _POSIX_C_SOURCE 200809L
#include "call_diagnostics.h"
#include "styxrpc/diagnostics.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static char engine[16]; /* Validated host label set before starting call threads. */
static uint64_t calls;  /* Sequence of emitted call reports, under the stderr lock. */

#include "diagnostic_timing.inc"


/* EN/RU: See diagnostics.h. / См. diagnostics.h. */
int styxrpc_call_diagnostics_enable(const char *label)
{
    size_t size = label ? strlen(label) : 0;
    if (!size || size >= sizeof(engine) || strspn(label, "abcdefghijklmnopqrstuvwxyz0123456789_-") != size)
    {
        return 0;
    }
    memcpy(engine, label, size + 1U);
    return 1;
}


/* EN/RU: See call_diagnostics.h. / См. call_diagnostics.h. */
uint64_t styxrpc_call_started(void)
{
    return engine[0] ? diagnostic_now() : 0;
}


/* EN: Format one complete line using only a checked kind and a fixed outcome.
 * Serialize concurrent output. Duration excludes formatting and the output lock.
 * RU: Записать целую строку с проверенным видом и фиксированным исходом.
 * Сериализовать вывод. Длительность не включает форматирование и замок вывода. */
static void emit(uint64_t start, StyxRpcCallKind kind, const char *outcome)
{
    static const char *const kinds[] = {"scalar", "managed", "graph", "channel"}; /* Stable profile labels. */
    StyxRpcDuration elapsed = {0};
    diagnostic_finish(&elapsed, start);
    if (elapsed.samples)
    {
        flockfile(stderr);
        diagnostic_add(&calls, 1);
        fprintf(stderr, "NATIVESTYXRPC_CALL engine=%s id=%" PRIu64 " kind=%s outcome=%s elapsed_ns=%" PRIu64 "\n",
            engine, calls, kinds[kind], outcome, elapsed.total_ns);
        funlockfile(stderr);
    }
}


/* EN/RU: See call_diagnostics.h. / См. call_diagnostics.h. */
StyxRpcOutcome styxrpc_call_finished(uint64_t start, StyxRpcCallKind kind, StyxRpcOutcome outcome)
{
    static const char *const names[] = {"ok", "remote_error", "not_sent", "uncertain",
        "cancelled", "cancelled_uncertain"}; /* Index is the contiguous StyxRpcOutcome value. */
    if (start)
    {
        emit(start, kind, names[outcome]);
    }
    return outcome;
}


/* EN/RU: See call_diagnostics.h. / См. call_diagnostics.h. */
void styxrpc_call_raised(uint64_t start, StyxRpcCallKind kind)
{
    if (start)
    {
        emit(start, kind, "error");
    }
}
