/* Copyright (c) 2026 bhgv
 * EN: Sample and format owner-thread playback and process statistics for .state.
 * RU: Получение и форматирование статистики плеера и процесса для .state.
 */
#define _POSIX_C_SOURCE 200809L /* Expose optional POSIX owner CPU and monotonic clocks. */
#include "playback_internal.h"
#include "../core/function_profile_store.h"
#include "flashvm/gc.h"
#include "../gc/background/background.h"
#include "styxrpc/diagnostics.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* EN: Format CPU use for this owner thread since the previous sample when clocks exist.
 * RU: Вычислить загрузку потока владельца с прошлого снимка при наличии часов. */
static int owner_cpu(FVM_StyxRpcPlayback *playback, double *percent)
{
#if defined(CLOCK_MONOTONIC) && defined(CLOCK_THREAD_CPUTIME_ID)
    struct timespec wall_time, cpu_time;
    double wall, cpu;
    int measured;
    if (clock_gettime(CLOCK_MONOTONIC, &wall_time) || clock_gettime(CLOCK_THREAD_CPUTIME_ID, &cpu_time))
    {
        return 0;
    }
    wall = (double)wall_time.tv_sec + (double)wall_time.tv_nsec / 1000000000.0;
    cpu = (double)cpu_time.tv_sec + (double)cpu_time.tv_nsec / 1000000000.0;
    measured = playback->last_wall > 0 && wall > playback->last_wall && cpu >= playback->last_cpu;
    if (measured)
    {
        *percent = (cpu - playback->last_cpu) / (wall - playback->last_wall) * 100.0;
    }
    playback->last_wall = wall;
    playback->last_cpu = cpu;
    return measured;
#else
    (void)playback;
    (void)percent;
    return 0;
#endif
}


/* EN: Append the most expensive completed function intervals after the debugger
 * frames. Fit only whole rows in the borrowed state buffer.
 * RU: Добавить самые затратные завершённые вызовы после кадров отладчика.
 * Записывать лишь целые строки в заимствованный буфер состояния. */
static size_t append_profile(char *bytes, size_t capacity)
{
    FVM_FunctionProfileSample sample;
    int count;
    size_t used;
    unsigned i;
    fvm_function_profile_read(&sample);
    count = snprintf(bytes, capacity, "profile.enabled=%u\nprofile.sites=%u\nprofile.dropped=%" PRIu64 "\n",
        sample.enabled, sample.sites, sample.dropped);
    if (count < 0 || (size_t)count >= capacity)
    {
        return 0;
    }
    used = (size_t)count;
    for (i = 0; i < sample.used; ++i)
    {
        char line[FVM_FUNCTION_PROFILE_LINE];
        if (!fvm_function_profile_line(sample.rows + i, line, sizeof(line)))
        {
            break;
        }
        count = snprintf(bytes + used, capacity - used, "profile.row.%u=%s\n", i, line);
        if (count < 0 || (size_t)count >= capacity - used)
        {
            break;
        }
        used += (size_t)count;
    }
    return used;
}


/* EN: Append measured process metrics while preserving space for application telemetry.
 * RU: Дописать измерения процесса, оставив место для статистики приложения. */
static size_t append_process(FVM_StyxRpcPlayback *playback, char *bytes, size_t capacity)
{
    FVM_StyxRpcProcessStats current;
    unsigned i;
    size_t used;
    int count;
    if (!fvm_styxrpc_process_stats(&current))
    {
        count = snprintf(bytes, capacity, "process.threads=unavailable\nprocess.rss_bytes=unavailable\n");
        return count >= 0 && (size_t)count < capacity ? (size_t)count : 0;
    }
    count = snprintf(bytes, capacity, "process.threads=%u\nprocess.rss_bytes=%lu\nprocess.cpu_rows=%u\n",
        current.count, current.rss, current.used);
    if (count < 0 || (size_t)count >= capacity)
    {
        return 0;
    }
    used = (size_t)count;
    for (i = 0; i < current.used; ++i)
    {
        char cpu[32];
        double percent;
        strcpy(cpu, "unavailable");
        if (fvm_styxrpc_thread_cpu(&playback->process, current.rows + i, current.time - playback->process.time, &percent))
        {
            snprintf(cpu, sizeof(cpu), "%.2f", percent);
        }
        count = snprintf(bytes + used, capacity - used, "process.thread.%lu.cpu_percent=%s\n", current.rows[i].id, cpu);
        if (count < 0 || (size_t)count >= capacity - used)
        {
            break;
        }
        used += (size_t)count;
    }
    playback->process = current;
    return used;
}


/* EN: Append a detached native transport snapshot, when profiling is enabled.
 * RU: Дописать независимый снимок транспорта при включённом профилировании. */
static size_t append_transport(FVM_StyxRpcPlayback *playback, char *bytes, size_t capacity)
{
    StyxRpcServerDiagnostics stats;
    int count;
    if (!styxrpc_server_diagnostics_read(playback->message_server, &stats))
    {
        return 0;
    }
    count = snprintf(bytes, capacity, "rpc.clients=%lu\nrpc.reply_bytes=%lu\nrpc.free_slots=%u\nrpc.pending_io=%lu\n"
        "rpc.turns=%" PRIu64 "\nrpc.wait_samples=%" PRIu64 "\nrpc.wait_ns=%" PRIu64
        "\nrpc.wait_max_ns=%" PRIu64 "\nrpc.dispatch_samples=%" PRIu64 "\nrpc.dispatch_ns=%" PRIu64
        "\nrpc.dispatch_max_ns=%" PRIu64 "\nrpc.owner_io_samples=%" PRIu64
        "\nrpc.owner_io_ns=%" PRIu64 "\nrpc.owner_io_max_ns=%" PRIu64 "\n",
        (unsigned long)stats.state.clients, (unsigned long)stats.state.reply_bytes, stats.state.free_slots,
        (unsigned long)stats.state.pending_io, stats.turns,
        stats.waiting.samples, stats.waiting.total_ns, stats.waiting.max_ns, stats.dispatch.samples,
        stats.dispatch.total_ns, stats.dispatch.max_ns, stats.owner_io.samples, stats.owner_io.total_ns,
        stats.owner_io.max_ns);
    return count >= 0 && (size_t)count < capacity ? (size_t)count : 0;
}


/* EN: Copy the enabled peer registry report into this detached state reply.
 * The named service runs independently of the stopped playback owner.
 * RU: Добавить отчёт включённого реестра в снимок состояния. Служба имён
 * работает независимо от остановленного владельца плеера. */
static size_t append_registry(FVM_StyxRpcPlayback *playback, char *bytes, size_t capacity)
{
    StyxRpcServerDiagnostics profile;
    unsigned char *report;
    size_t size;
    struct StyxClient *client = playback->named ? playback->named : playback->spec.session;
    if (!client || !styxrpc_server_diagnostics_read(playback->message_server, &profile) ||
        styxrpc_named_diagnostics_fetch(client, &report, &size) != STYXRPC_IO_OK)
    {
        return 0;
    }
    if (size > capacity)
    {
        size = 0;
    }
    if (size)
    {
        memcpy(bytes, report, size);
    }
    free(report);
    return size;
}


/* EN/RU: See playback_internal.h. / См. playback_internal.h. */
int fvm_styxrpc_playback_snapshot(void *data, char *bytes, size_t capacity, size_t *used)
{
    static const char *const states[] = {"empty", "ready", "running", "paused", "debug", "failed"};
    FVM_StyxRpcPlayback *playback = data;
    FVM_GCStats gc;
    FVM_GCBackgroundStats background;
    FVM_GCStringStats strings;
    FVM_ExecutionStats execution;
    double cpu;
    char load[32];
    int length;
    size_t used_bytes, extra = 0;
    memset(&gc, 0, sizeof(gc));
    memset(&strings, 0, sizeof(strings));
    memset(&execution, 0, sizeof(execution));
    gc.struct_size = sizeof(gc);
    execution.struct_size = sizeof(execution);
    fvm_gc_background_stats(playback->context, &background);
    if (playback->context &&
        (fvm_gc_stats(playback->context, &gc) != FVM_OK ||
         fvm_gc_string_stats(playback->context, &strings) != FVM_OK ||
         fvm_execution_get_stats(playback->context, &execution) != FVM_OK))
    {
        return 0;
    }
    strcpy(load, "unavailable");
    if (owner_cpu(playback, &cpu))
    {
        snprintf(load, sizeof(load), "%.2f", cpu);
    }
    length = snprintf(bytes, capacity,
        "state=%s\nlast_result=%d\nticks=%lu\nthreads.owner=1\nthread.owner.cpu_percent=%s\n"
        "swf_bytes=%lu\nstring_bytes=%lu\nlive_objects=%lu\npinned_objects=%lu\ngc_pending=%lu\n"
        "gc.workers=%u\ngc.submitted=%lu\ngc.completed=%lu\ngc.detached=%lu\ngc.released=%lu\ngc.in_flight=%d\n"
        "gc.omitted_rows=%lu\ngc.capture_owner_ms=%.3f\ngc.capture_owner_max_ms=%.3f\n"
        "gc.commit_owner_ms=%.3f\ngc.commit_owner_max_ms=%.3f\n"
        "interpreter_entries=%lu\nnative_entries=%lu\ncompiled_bodies=%lu\n"
        "movies_loaded=%lu\nmovie_load_errors=%lu\nlast_movie_result=%d\n",
        states[playback->debug.sample.stopped ? PLAYBACK_DEBUG : playback->state], (int)playback->last, playback->ticks, load,
        (unsigned long)playback->size, (unsigned long)strings.allocated_bytes,
        gc.live_objects, gc.pinned_objects, gc.pending_allocations,
        background.workers, background.submitted, background.completed, background.detached,
        background.released, background.pending,
        background.omitted_rows, background.capture.total_ms, background.capture.max_ms,
        background.commit.total_ms, background.commit.max_ms,
        execution.interpreter_entries, execution.native_entries, execution.compiled_bodies,
        playback->movies ? playback->movies->loaded : 0UL,
        playback->movies ? playback->movies->failed : 0UL,
        playback->movies ? (int)playback->movies->last : FVM_OK);
    if (length < 0 || (size_t)length >= capacity)
    {
        return 0;
    }
    used_bytes = (size_t)length;
    length = snprintf(bytes + used_bytes, capacity - used_bytes,
        "gc.exact=%lu\ndebug.reload=%lu\ndebug.image=%lu\ndebug.finish.control=1\ndebug.watch.control=1\n%s",
        background.exact, playback->reload_count, playback->source_epoch, playback->spec.session ? "debug.project=FVP1\n" : "");
    if (length >= 0 && (size_t)length < capacity - used_bytes)
    {
        used_bytes += (size_t)length;
    }
    if (playback->symbols || playback->symbol_state)
    {
        length = snprintf(bytes + used_bytes, capacity - used_bytes, "debug.symbols=%s\n%s",
            playback->symbol_state > 0 ? "loaded" : playback->symbol_state < 0 ? "rejected" : "pending",
            playback->symbol_state > 0 ? "debug.line.control=1\n" : "");
        if (length >= 0 && (size_t)length < capacity - used_bytes)
        {
            used_bytes += (size_t)length;
        }
    }
    if (playback->context && playback->symbol_state > 0)
    {
        const char *entry = playback->abc.count ? playback->abc.units[0].path : NULL;
        used_bytes += fvm_debug_snapshot_points(playback->context, entry, bytes + used_bytes, capacity - used_bytes);
    }
    used_bytes += fvm_styxrpc_debug_tasks_sample(playback, bytes + used_bytes, capacity - used_bytes);
    used_bytes += append_transport(playback, bytes + used_bytes, capacity - used_bytes);
    used_bytes += append_profile(bytes + used_bytes, capacity - used_bytes);
    used_bytes += append_registry(playback, bytes + used_bytes, capacity - used_bytes);
    used_bytes += append_process(playback, bytes + used_bytes, capacity - used_bytes);
    if (playback->spec.statistics)
    {
        size_t remaining = capacity - used_bytes;
        if (!playback->spec.statistics(playback->spec.host, bytes + used_bytes, remaining, &extra) || extra > remaining)
        {
            return 0;
        }
    }
    *used = used_bytes + extra;
    return 1;
}
