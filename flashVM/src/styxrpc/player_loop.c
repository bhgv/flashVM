/* Copyright (c) 2026 bhgv
 * EN: Schedule wire, window and ActionScript owner work independently of the SWF clock.
 * RU: Планирование ввода, транспорта и задач ActionScript независимо от кадров SWF.
 */
#include "player_loop.h"
#include "playback_clock.h"
#include "flashvm/timers.h"
#include "../gc/background/background.h"
#include "../../ports/monotonic_port.h"
#include <limits.h>
#include <stdio.h>

/* EN: Run timers and one bounded AS owner turn. Honor the application's pending-work hint.
 * RU: Обработать таймеры и ограниченную порцию AS. Учесть признак незавершённой работы. */
static FVM_Result dispatch(FVM_Context *context, FVM_Object *root, void *state)
{
    int *wait_ms = state;
    FVM_Value work;
    FVM_Result result;
    unsigned int delivered;
    unsigned long wait;
    int timers_pending;
    int gc_more;
    if (!fvm_styxrpc_player_terminal_enabled(context))
    {
        return fvm_gc_background_step(context, NULL);
    }
    result = fvm_timers_poll(context, &delivered);
    if (result == FVM_OK)
    {
        result = fvm_object_call(context, root, "onTerminalEvent", 0, NULL, &work);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (work.type == FVM_VALUE_NUMBER && work.number >= 0 && work.number <= INT_MAX &&
        (*wait_ms < 0 || *wait_ms > (int)work.number))
    {
        *wait_ms = (int)work.number;
    }
    result = fvm_gc_background_step(context, &gc_more);
    if (result != FVM_OK)
    {
        return result;
    }
    if (gc_more)
    {
        *wait_ms = 0;
    }
    result = fvm_timers_next_delay(context, *wait_ms < 0 ? (unsigned long)INT_MAX :
        (unsigned long)*wait_ms, &wait, &timers_pending);
    if (result == FVM_OK && timers_pending)
    {
        *wait_ms = (int)wait;
    }
    return result;
}


/* EN: Keep ordinary movie advancement on its monotonic deadline with no catch-up burst.
 * RU: Продвигать обычный фильм по монотонному сроку без серии догоняющих кадров. */
static int advance(FVM_StyxRpcPlayback *playback, double *deadline, unsigned long *previous, int *wait_ms)
{
    FVM_Context *context;
    FVM_Object *root;
    double period, now, remaining;
    unsigned long schedule;
    if (!fvm_styxrpc_playback_clock(playback, &period, &schedule) ||
        (fvm_styxrpc_playback_scene(playback, &context, &root) &&
         fvm_styxrpc_player_terminal_enabled(context)))
    {
        *deadline = 0;
        return 1;
    }
    if (!fvm_port_monotonic_ms(&now))
    {
        return 0;
    }
    if (!*deadline || schedule != *previous)
    {
        *deadline = now;
        *previous = schedule;
    }
    if (now >= *deadline)
    {
        FVM_Result result = fvm_styxrpc_playback_tick(playback, 1);
        if (result != FVM_OK)
        {
            fprintf(stderr, "flashvm_styx_player: movie tick failed with status %d\n", (int)result);
        }
        if (fvm_styxrpc_playback_scene(playback, &context, &root) &&
            fvm_styxrpc_player_terminal_enabled(context))
        {
            *deadline = 0;
            return 1;
        }
        *deadline += period;
        if (!fvm_port_monotonic_ms(&now))
        {
            return 0;
        }
        if (*deadline <= now)
        {
            *deadline = now + period;
        }
    }
    remaining = *deadline - now;
    *wait_ms = (int)remaining;
    *wait_ms += *wait_ms < remaining;
    return 1;
}


/* EN/RU: See player_loop.h. / См. player_loop.h. */
int fvm_styxrpc_player_loop(StyxRpcServer *server, FVM_StyxRpcPlayback *playback, FVM_PairedView *view,
    const volatile sig_atomic_t *stopping)
{
    unsigned long previous = 0;
    double deadline = 0;
    for (;;)
    {
        int wait_ms = -1;
        int presentation;
        if (stopping && *stopping)
        {
            return 0;
        }
        if (!advance(playback, &deadline, &previous, &wait_ms))
        {
            return 1;
        }
        presentation = fvm_paired_view_step(view, playback, dispatch, &wait_ms);
        if (presentation <= 0)
        {
            if (presentation < 0)
            {
                fputs("flashvm_styx_player: owner dispatch failed\n", stderr);
            }
            return presentation < 0;
        }
        if (stopping && (wait_ms < 0 || wait_ms > 250))
        {
            wait_ms = 250;
        }
        if (!styxrpc_server_step_for(server, wait_ms))
        {
            return 0;
        }
    }
}
