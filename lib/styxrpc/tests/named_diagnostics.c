/* Copyright (c) 2026 bhgv
 * EN: Check opt-in counters at successive registry states and after lease retirement.
 * RU: Проверять включаемые счётчики на этапах работы и после закрытия аренд.
 */
#include "styxrpc/diagnostics.h"
#include "styxrpc/named_srecord.h"
#include <stdio.h>
#include <string.h>


/* EN: Submit one bounded test request. Data is borrowed for the call only.
 * RU: Передать один ограниченный запрос. Data заимствовано только на время вызова. */
static int request(StyxRpcNamedEndpoint *endpoint, unsigned char op, const void *body, size_t size)
{
    unsigned char frame[STYXRPC_NAMED_HEADER + 32];
    if (!endpoint || size > sizeof(frame) - STYXRPC_NAMED_HEADER)
    {
        return 0;
    }
    frame[0] = op;
    for (size_t i = 1; i < STYXRPC_NAMED_HEADER; ++i)
    {
        frame[i] = (unsigned char)(size >> (8 * (STYXRPC_NAMED_HEADER - 1 - i)));
    }
    if (size)
    {
        memcpy(frame + STYXRPC_NAMED_HEADER, body, size);
    }
    return styxrpc_named_submit(endpoint, 0, frame, STYXRPC_NAMED_HEADER + size);
}


/* EN: Consume the complete length prefix and optional expected body from one endpoint.
 * RU: Принять полный префикс длины и необязательное ожидаемое тело от участника. */
static int response(StyxRpcNamedEndpoint *endpoint, const void *expected, size_t size)
{
    unsigned char frame[STYXRPC_NAMED_REPLY + 32];
    size_t used;
    return styxrpc_named_reply(endpoint, 0, frame, sizeof(frame), &used) &&
        used == STYXRPC_NAMED_REPLY + size && !frame[0] && !frame[1] && !frame[2] && frame[3] == size &&
        (!size || !memcmp(frame + STYXRPC_NAMED_REPLY, expected, size));
}


/* EN: Inspect the live report through its own fid, with the actual recv still pending.
 * RU: Прочитать живой отчёт через отдельный fid, пока реальный recv ждёт. */
static int waiting_report(StyxRpcNamedRegistry *registry)
{
    StyxRpcNamedEndpoint *monitor = styxrpc_named_endpoint(registry);
    unsigned char bytes[1024];
    size_t size;
    int ok = request(monitor, STYXRPC_NAMED_STATS, NULL, 0) &&
        styxrpc_named_reply(monitor, 0, bytes, sizeof(bytes) - 1, &size) && size > STYXRPC_NAMED_REPLY;
    if (ok)
    {
        bytes[size] = 0;
        const char *line = (const char *)bytes + STYXRPC_NAMED_REPLY;
        ok = strstr(line, "waiting_receivers=1 ") && strstr(line, "requests=3 ");
    }
    styxrpc_named_retire(monitor);
    return ok;
}


/* EN: Exercise a real blocked recv, an abandoned recv and a rejected frame. No host pointers escape.
 * RU: Проверить ожидание recv, его закрытие и отказ кадра. Указатели хоста не покидают процесс. */
int main(void)
{
    StyxRpcNamedRegistry *registry = styxrpc_named_registry(NULL, NULL, NULL, NULL);
    StyxRpcNamedDiagnostics stats = {.requests = 42};
    int ok = registry && !styxrpc_named_diagnostics_read(registry, &stats) && stats.requests == 42 &&
        styxrpc_named_diagnostics_enable(registry);
    StyxRpcNamedEndpoint *writer = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *reader = styxrpc_named_endpoint(registry);
    StyxRpcNamedEndpoint *invalid = styxrpc_named_endpoint(registry);
    const unsigned char enrollment[] = {0, '/', 't'};
    const unsigned char body[] = {35};
    unsigned char wire[32];
    size_t size;
    ok = ok && request(writer, STYXRPC_NAMED_OPEN_SRECORD, enrollment, sizeof(enrollment)) &&
        request(reader, STYXRPC_NAMED_OPEN_SRECORD, enrollment, sizeof(enrollment)) &&
        request(reader, STYXRPC_NAMED_READ, NULL, 0) && styxrpc_named_diagnostics_read(registry, &stats) &&
        stats.names == 1 && stats.participants == 2 && stats.waiting_receivers == 1 && waiting_report(registry) &&
        fvm_sunified_write(STYXRPC_SRECORD_BYTE, body, sizeof(body), wire, sizeof(wire), &size) == FVM_S_OK &&
        request(writer, STYXRPC_NAMED_WRITE, wire, size) && response(reader, wire, size) &&
        response(writer, NULL, 0) && request(reader, STYXRPC_NAMED_READ, NULL, 0);
    if (ok)
    {
        ok = request(invalid, STYXRPC_NAMED_OPEN_SRECORD, enrollment, sizeof(enrollment)) &&
            !request(invalid, STYXRPC_NAMED_WRITE, body, sizeof(body));
    }
    styxrpc_named_retire(reader);
    styxrpc_named_retire(writer);
    styxrpc_named_retire(invalid);
    ok = ok && styxrpc_named_diagnostics_read(registry, &stats) && !stats.names && !stats.participants &&
        !stats.waiting_receivers && stats.requests == 7 && stats.rejected == 1 && stats.abandoned == 1 &&
        stats.sends == 1 && stats.receives == 1 && stats.sent_bytes == size && stats.received_bytes == size &&
        stats.recv_wait.samples == 1 && stats.recv_wait.total_ns >= stats.recv_wait.max_ns;
    styxrpc_named_destroy(registry);
    puts(ok ? "PASS named diagnostics" : "FAIL named diagnostics");
    return ok ? 0 : 1;
}
