/* Copyright (c) 2026 bhgv
 * EN: Encode the native AVM1 task snapshot for the existing .state file.
 * RU: Кодировать нативный снимок задач AVM1 для существующего файла .state.
 */
#define _POSIX_C_SOURCE 200809L /* Counted snprintf in the C89 build profile. */
#include "playback_internal.h"
#include "../core/source_debug_view.h"
#include <stdio.h>
#include <string.h>


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
int fvm_styxrpc_watch_command(FVM_StyxRpcPlayback *playback, const char *bytes, size_t size)
{
    PlaybackDebug *debug = &playback->debug;
    FVM_DebugWatchQuery query;
    int accepted;
    if (!fvm_debug_watch_query(&query, bytes, size))
    {
        return 0;
    }
    if (query.task)
    {
        accepted = fvm_debug_tasks_watch(playback->debug_tasks, &query, &debug->watch_page);
    }
    else
    {
        accepted = !debug->resume && debug->sample.stopped && debug->sample.stop == query.stop &&
            fvm_debug_task_command(playback->debug_tasks, FVM_DEBUG_TASK_IDLE, 0, &query.task) < 0 &&
            fvm_debug_watch_page(playback->context, debug->watch_index, &query, &debug->watch_page);
    }
    if (accepted)
    {
        debug->watch_query = query;
    }
    return accepted;
}


/* EN: Append the latest matching page without mixing it with the regular graph.
 * RU: Дописать последнюю совпадающую страницу отдельно от обычного графа. */
static size_t append_watch(const PlaybackDebug *debug, const FVM_DebugSnapshot *sample,
    unsigned long task, char *bytes, size_t capacity)
{
    static const char prefix[] = "debug.watch.page=";
    const size_t start = sizeof(prefix) - 1;
    size_t size;
    if (!sample->stopped || debug->watch_query.stop != sample->stop || debug->watch_query.task != task ||
        capacity <= start + 1)
    {
        return 0;
    }
    size = fvm_debug_watch_page_text(&debug->watch_query, &debug->watch_page, bytes + start, capacity - start - 1);
    if (!size)
    {
        return 0;
    }
    memcpy(bytes, prefix, start);
    bytes[start + size] = '\n';
    return start + size + 1;
}


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
size_t fvm_styxrpc_debug_tasks_sample(FVM_StyxRpcPlayback *playback, char *bytes, size_t capacity)
{
    FVM_DebugTaskView view;
    size_t used;
    int count;
    unsigned int i;
    if (!playback->debug_tasks || !playback->debug.attached)
    {
        used = append_watch(&playback->debug, &playback->debug.sample, 0, bytes, capacity);
        return used + fvm_styxrpc_debug_sample(&playback->debug, bytes + used, capacity - used);
    }
    fvm_debug_tasks_read(playback->debug_tasks, &view);
    count = snprintf(bytes, capacity, "debug.target=%lu\ndebug.task=0 %c\n",
        view.selected, playback->debug.sample.stopped ? 's' :
        playback->state != PLAYBACK_RUNNING || playback->debug.pause_pending ? 'p' : 'r');
    if (count < 0 || (size_t)count >= capacity)
    {
        return 0;
    }
    used = (size_t)count;
    for (i = 0; i < view.count; ++i)
    {
        count = snprintf(bytes + used, capacity - used, "debug.task=%lu %c\n",
            view.rows[i].id, view.rows[i].state);
        if (count < 0 || (size_t)count >= capacity - used)
        {
            break;
        }
        used += (size_t)count;
    }
    if (!view.selected)
    {
        used += append_watch(&playback->debug, &playback->debug.sample, 0, bytes + used, capacity - used);
        used += fvm_styxrpc_debug_sample(&playback->debug, bytes + used, capacity - used);
    }
    else if (view.stop.stopped)
    {
        used += append_watch(&playback->debug, &view.stop, view.selected, bytes + used, capacity - used);
        used += fvm_debug_snapshot_text(&view.stop, bytes + used, capacity - used);
    }
    else
    {
        count = snprintf(bytes + used, capacity - used, "debug.state=%s\n", view.live ? "armed" : "gone");
        if (count >= 0 && (size_t)count < capacity - used)
        {
            used += (size_t)count;
        }
    }
    return used;
}


/* EN: Broadcast to all live owners. The timeline is controlled on this thread.
 * RU: Разослать команду живым задачам. Шкала управляется в этом потоке. */
int fvm_styxrpc_debug_group(FVM_StyxRpcPlayback *playback, int pause)
{
    PlaybackDebug *debug = &playback->debug;
    if (debug->resume < 0 || playback->state == PLAYBACK_FAILED)
    {
        return 0;
    }
    if (pause && !debug->sample.stopped && playback->state == PLAYBACK_RUNNING)
    {
        if (fvm_debug_step_action(playback->context) != FVM_OK)
        {
            return 0;
        }
        debug->pause_pending = 1;
    }
    else if (!pause)
    {
        fvm_debug_cancel_step(playback->context);
        debug->pause_pending = 0;
        debug->enter_source = 0;
        if (debug->sample.stopped)
        {
            debug->resume = 1;
        }
        else if (playback->state != PLAYBACK_RUNNING)
        {
            playback->state = PLAYBACK_RUNNING;
            ++playback->schedule;
        }
    }
    fvm_debug_tasks_group(playback->debug_tasks, pause);
    return 1;
}
