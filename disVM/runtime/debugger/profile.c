/* Copyright (c) 2026 bhgv
 * EN: Copy process and function timings for one native debug request.
 * RU: Скопировать статистику процесса и замеры функций для команды отладки.
 */
#include "lib9.h"
#include "dat.h"
#include "interp.h"
#include "internal.h"
#include "diagnostics/function_profile.h"
#include "function_profile_store.h"
#include "styxrpc_stats_port.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static FVM_StyxRpcProcessStats previous; /* Last successful kernel sample under the supervisor lock. */


/* EN: Compare the sampled thread counters to the last snapshot. Write the ID
 * and percentage of the busiest matched thread, or leave unavailable fields.
 * RU: Сопоставить счётчики потоков с прошлым снимком. Записать ID и процент
 * самого занятого из найденных потоков или оставить отметку недоступности. */
static void hottest(const FVM_StyxRpcProcessStats *sample, char *id, size_t id_size,
    char *cpu, size_t cpu_size)
{
    unsigned long thread = 0;
    double best = -1;
    fvm_port_sync_lock(dvm_debug_service.lock);
    for (unsigned i = 0; i < sample->used; ++i)
    {
        double percent;
        if (fvm_styxrpc_thread_cpu(&previous, sample->rows + i, sample->time - previous.time, &percent) &&
            percent > best)
        {
            best = percent;
            thread = sample->rows[i].id;
        }
    }
    if (sample->time > previous.time)
    {
        previous = *sample;
    }
    fvm_port_sync_unlock(dvm_debug_service.lock);
    if (thread)
    {
        snprintf(id, id_size, "%lu", thread);
        snprintf(cpu, cpu_size, "%.2f", best);
    }
}


/* EN/RU: See internal.h. / См. internal.h. */
void dvm_debug_profile(char *output, size_t capacity)
{
    FVM_FunctionProfileSample profile;
    FVM_StyxRpcProcessStats process;
    char threads[32] = "unavailable";
    char rss[32] = "unavailable";
    char id[32] = "unavailable";
    char cpu[32] = "unavailable";
    dvm_function_profile_read(&profile);
    if (fvm_styxrpc_process_stats(&process))
    {
        snprintf(threads, sizeof(threads), "%u", process.count);
        if (process.rss)
        {
            snprintf(rss, sizeof(rss), "%lu", process.rss);
        }
        hottest(&process, id, sizeof(id), cpu, sizeof(cpu));
    }
    int length = snprintf(output, capacity,
        "{\"ok\":true,\"profile.enabled\":%u,\"profile.sites\":%u,\"profile.dropped\":%" PRIu64
        ",\"process.threads\":\"%s\",\"process.rss_bytes\":\"%s\",\"process.busy_tid\":\"%s\","
        "\"process.busy_cpu_percent\":\"%s\"",
        profile.enabled, profile.sites, profile.dropped, threads, rss, id, cpu);
    if (length < 0 || capacity < 4 || (size_t)length > capacity - 4)
    {
        snprintf(output, capacity, "{\"ok\":false,\"error\":\"profile exceeds response bound\"}\n");
        return;
    }
    size_t used = (size_t)length;
    for (unsigned i = 0; i < profile.used; ++i)
    {
        char row[FVM_FUNCTION_PROFILE_LINE];
        if (!fvm_function_profile_line(profile.rows + i, row, sizeof(row)))
        {
            break;
        }
        length = snprintf(output + used, capacity - used, ",\"profile.row.%u\":\"%s\"", i, row);
        if (length < 0 || (size_t)length > capacity - used - 3)
        {
            break;
        }
        used += (size_t)length;
    }
    memcpy(output + used, "}\n", 3);
}
