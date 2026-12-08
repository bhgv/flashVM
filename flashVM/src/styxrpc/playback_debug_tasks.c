/* Copyright (c) 2026 bhgv
 * EN: Encode the native AVM1 task snapshot for the existing .state file.
 * RU: Кодировать нативный снимок задач AVM1 для существующего файла .state.
 */
#define _POSIX_C_SOURCE 200809L /* Counted snprintf in the C89 build profile. */
#include "playback_internal.h"
#include "../core/source_debug_view.h"
#include <stdio.h>


/* EN/RU: See playback_debug.h. / См. playback_debug.h. */
size_t fvm_styxrpc_debug_tasks_sample(FVM_StyxRpcPlayback *playback, char *bytes, size_t capacity)
{
    FVM_DebugTaskView view;
    size_t used;
    int count;
    unsigned int i;
    if (!playback->debug_tasks || !playback->debug.attached)
    {
        return fvm_styxrpc_debug_sample(&playback->debug, bytes, capacity);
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
        used += fvm_styxrpc_debug_sample(&playback->debug, bytes + used, capacity - used);
    }
    else if (view.stop.stopped)
    {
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
