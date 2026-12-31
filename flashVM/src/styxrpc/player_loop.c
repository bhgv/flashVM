/* Copyright (c) 2026 bhgv
 * EN: Schedule wire, window and ActionScript owner work independently of the SWF clock.
 * RU: Планирование ввода, транспорта и задач ActionScript независимо от кадров SWF.
 */
#include "player_loop.h"
#include "player_input_route.h"
#include "player_backtrace.h"
#include "playback_clock.h"
#include "playback_internal.h"
#include "flashvm/gc.h"
#include "flashvm/crash.h"
#include "flashvm/timers.h"
#include "../gc/background/interactive.h"
#include "../standard/async_worker.h"
#include "../../ports/monotonic_port.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* EN: Owner observations since the last run of the event-driven AS handler.
 * RU: Состояние владельца с последнего вызова обработчика AS. */
typedef struct PlayerEvents
{
    FVM_StyxRpcPlayback *playback; /* Borrowed playback for detached wake sequencing. */
    unsigned long worker;        /* Last delivered detached-worker signal. */
    FVM_PairedView *view;          /* Borrowed window or capture view. */
    StyxRpcTerminal *terminal;    /* Borrowed mailbox owned by the session. */
    int *wait;                    /* Borrowed deadline of the current native turn. */
    unsigned long schedule;       /* Running playback epoch of this turn. */
    unsigned long movie;          /* Epoch already dispatched, zero before the first run. */
    unsigned long input;          /* Last serviced window activity. */
    unsigned long publications;   /* Last accepted async binding revision handled by the movie. */
    StyxRpcMessagePort *port;     /* Last observed mailbox identity, never dereferenced here. */
    size_t incoming;             /* Last observed pending frame size after the script ran. */
    int writable;                /* Last observed send credit after the script ran. */
    int trace_frames;            /* Print the string policy alongside frame measurements. */
    int gc_followup;             /* [GC:] Revisit automatic GC once input and display work drain. */
    double gc_capture_ms;        /* [GC:] Last sampled owner capture total for this movie. */
    double gc_commit_ms;         /* [GC:] Last sampled owner total for this movie. */
    double due;                  /* AS deadline, or negative until new work arrives. */
} PlayerEvents;


/* EN: Read one explicit Boolean option on a paired service.
 * RU: Прочитать явный логический параметр парного сервиса. */
static int owner_flag(FVM_Context *context, const char *service, const char *flag)
{
    FVM_Value object, enabled;
    return fvm_get_global(context, service, &object) == FVM_OK && object.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, object.object, flag, &enabled) == FVM_OK &&
        enabled.type == FVM_VALUE_BOOLEAN && enabled.boolean;
}


/* [GC:] EN: Opt the hosted window script into reclaimable temporary strings.
 * Apply the opted-in policy at the first event safe point. The legacy input
 * flag controls AVM1 polling. AVM2 opts in on the terminal without enabling it.
 * RU: Включить сбор временных строк у оконного скрипта. Хост не держит
 * заимствованные строки между проходами. Флаг ввода управляет опросом AVM1.
 * AVM2 задаёт политику на терминале, сохраняя доставку событий. */
static FVM_Result enable_owner_strings(FVM_Context *context, int trace)
{
    if (owner_flag(context, "styxTerminal", "traceStrings") || owner_flag(context, "hostInput", "enabled"))
    {
        FVM_Result status = fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (trace)
    {
        int mode;
        if (fvm_gc_string_state(context, &mode) == FVM_OK)
        {
            fprintf(stderr, "FVM_PAIRED_STRINGS %s\n", mode == FVM_GC_STRINGS_TRACED ? "traced" : "arena");
        }
    }
    return FVM_OK;
}


/* EN: Reduce the borrowed wait to the script deadline. Round upward to avoid
 * zero-timeout retries before a positive deadline.
 * RU: Ограничить ожидание сроком скрипта. Округлить вверх, чтобы ожидание
 * не стало нулевым до наступления срока. */
static void limit_wait(int *wait, double remaining)
{
    int delay = remaining <= 0 ? 0 : remaining >= INT_MAX ? INT_MAX : (int)remaining;
    if (delay < INT_MAX && delay < remaining)
    {
        ++delay;
    }
    if (*wait < 0 || *wait > delay)
    {
        *wait = delay;
    }
}

/* EN: Run timers and one bounded AS owner turn. Honor the application's pending-work hint.
 * RU: Обработать таймеры и ограниченную порцию AS. Учесть признак незавершённой работы. */
static FVM_Result dispatch(FVM_Context *context, FVM_Object *root, void *state)
{
    PlayerEvents *events = state;
    int *wait_ms = events->wait;
    StyxRpcTerminal *terminal = events->terminal;
    FVM_Value work;
    FVM_Result result;
    unsigned int delivered = 0;
    unsigned long wait;
    int timers_pending;
    int gc_more;
    int handled = 0;
    double now;
    unsigned long activity;
    unsigned long publications;
    unsigned long worker;
    if (!fvm_styxrpc_player_terminal_enabled(context))
    {
        return fvm_gc_background_step(context, NULL);
    }
    if (!fvm_port_monotonic_ms(&now))
    {
        return FVM_ERROR;
    }
    if (events->movie != events->schedule)
    {
        events->gc_capture_ms = 0;
        events->gc_commit_ms = 0;
        result = enable_owner_strings(context, events->trace_frames);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    result = fvm_timers_next_delay(context, (unsigned long)INT_MAX, &wait, &timers_pending);
    if (result != FVM_OK)
    {
        return result;
    }
    if ((timers_pending && !wait) || fvm_async_owner_ready(context))
    {
        result = fvm_timers_poll(context, &delivered);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    activity = fvm_paired_view_activity(events->view);
    publications = fvm_async_owner_revision(context);
    worker = fvm_styxrpc_playback_worker_revision(events->playback);
    if (events->movie != events->schedule || events->input != activity || delivered ||
        events->publications != publications || events->worker != worker ||
        events->port != terminal->port || events->incoming != terminal->size ||
        events->writable != terminal->writable || (events->due >= 0 && events->due <= now))
    {
        int avm2;
        handled = 1;
        result = fvm_styxrpc_player_terminal_event(context, root, &work, &avm2);
        if (result != FVM_OK || !fvm_port_monotonic_ms(&now))
        {
            return result != FVM_OK ? result : FVM_ERROR;
        }
        result = fvm_async_owner_publish(context);
        if (result != FVM_OK)
        {
            return result;
        }
        events->movie = events->schedule;
        events->input = activity;
        events->publications = publications;
        events->worker = worker;
        events->port = terminal->port;
        events->incoming = terminal->size;
        events->writable = terminal->writable;
        events->due = -1;
        if (avm2 && work.type == FVM_VALUE_BOOLEAN && work.boolean)
        {
            fvm_paired_view_invalidate(events->view);
            events->due = now;
        }
        if (work.type == FVM_VALUE_NUMBER && work.number >= 0 && work.number <= INT_MAX)
        {
            events->due = now + work.number;
        }
    }
    if (events->due >= 0)
    {
        limit_wait(wait_ms, events->due - now);
    }
    if (handled || fvm_paired_view_busy(events->view))
    {
        result = fvm_gc_background_interactive(context, &events->gc_followup);
        gc_more = 0;
    }
    else
    {
        result = fvm_gc_background_step(context, &gc_more);
    }
    if (events->trace_frames)
    {
        double capture = fvm_gc_background_capture_ms(context);
        double total = fvm_gc_background_accept_ms(context);
        if (capture > events->gc_capture_ms)
        {
            fprintf(stderr, "FVM_PAIRED_GC_CAPTURE ms=%.3f handled=%d busy=%d\n",
                capture - events->gc_capture_ms, handled, fvm_paired_view_busy(events->view));
            events->gc_capture_ms = capture;
        }
        if (total > events->gc_commit_ms)
        {
            fprintf(stderr, "FVM_PAIRED_GC_ACCEPT ms=%.3f handled=%d busy=%d\n",
                total - events->gc_commit_ms, handled, fvm_paired_view_busy(events->view));
            events->gc_commit_ms = total;
        }
    }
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
static int advance(FVM_StyxRpcPlayback *playback, double *deadline, double *scheduled_period, unsigned long *previous,
    int *wait_ms, int *advanced)
{
    FVM_Context *context = NULL;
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
    else
    {
        *deadline += period - *scheduled_period;
    }
    if (now >= *deadline)
    {
        FVM_Result result;
        if (context)
        {
            fvm_crash_clear(context);
        }
        result = fvm_styxrpc_playback_tick(playback, 1);
        *advanced = 1;
        if (result != FVM_OK)
        {
            if (fvm_styxrpc_playback_scene(playback, &context, &root))
            {
                fvm_styxrpc_player_backtrace(context, 0, NULL);
            }
            fprintf(stderr, "flashvm_styx_player: movie tick failed with status %d\n", (int)result);
        }
        if (!fvm_styxrpc_playback_clock(playback, &period, &schedule) ||
            (fvm_styxrpc_playback_scene(playback, &context, &root) &&
             fvm_styxrpc_player_terminal_enabled(context)))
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
    *scheduled_period = period;
    remaining = *deadline - now;
    *wait_ms = (int)remaining;
    *wait_ms += *wait_ms < remaining;
    return 1;
}


/* EN/RU: See player_loop.h. / См. player_loop.h. */
int fvm_styxrpc_player_loop(StyxRpcServer *server, FVM_StyxRpcPlayback *playback, FVM_PairedView *view,
    StyxRpcTerminal *terminal, FVM_PairedMicrophone *microphone, FVM_PairedAudio *audio, FVM_PairedCamera *camera, FVM_PairedInput *input,
    const volatile sig_atomic_t *stopping)
{
    unsigned long previous = 0;
    double deadline = 0;
    double scheduled_period = 0;
    PlayerEvents events;
    const char *trace = getenv("FVM_PAIRED_FRAME_TIMING");
    memset(&events, 0, sizeof(events));
    events.view = view;
    events.playback = playback;
    events.terminal = terminal;
    events.due = -1;
    events.trace_frames = trace && strcmp(trace, "1") == 0;
    for (;;)
    {
        int wait_ms = -1;
        int advanced = 0;
        int presentation;
        double period = 0;
        double current_period;
        unsigned long current_schedule;
        FVM_Context *context;
        FVM_Object *root;
        if (stopping && __atomic_load_n(stopping, __ATOMIC_ACQUIRE))
        {
            return 0;
        }
        if (fvm_paired_audio_poll(audio, playback, &wait_ms) != FVM_OK)
        {
            fputs("flashvm_styx_player: audio queue dispatch failed\n", stderr);
            return 1;
        }
        if (fvm_paired_microphone_poll(microphone, playback, &wait_ms) != FVM_OK)
        {
            fputs("flashvm_styx_player: microphone dispatch failed\n", stderr);
            return 1;
        }
        if (fvm_paired_camera_poll(camera, playback, &wait_ms) != FVM_OK)
        {
            fputs("flashvm_styx_player: camera dispatch failed\n", stderr);
            return 1;
        }
        fvm_paired_view_input_epoch(view, playback->scene_epoch);
        if (fvm_paired_route_poll(input, view, playback, &wait_ms, &advanced) != FVM_OK)
        {
            fputs("flashvm_styx_player: input dispatch failed\n", stderr);
            return 1;
        }
        if (advanced)
        {
            fvm_paired_view_invalidate(view);
            events.due = 0;
        }
        if (!advance(playback, &deadline, &scheduled_period, &previous, &wait_ms, &advanced))
        {
            return 1;
        }
        fvm_styxrpc_playback_clock(playback, &period, &events.schedule);
        events.wait = &wait_ms;
        events.gc_followup = 0;
        if (fvm_styxrpc_playback_scene(playback, &context, &root))
        {
            fvm_crash_clear(context);
        }
        fvm_paired_view_input_epoch(view, playback->scene_epoch);
        presentation = fvm_paired_view_step(view, playback, dispatch, &events, advanced, &wait_ms);
        if (presentation <= 0)
        {
            if (presentation < 0)
            {
                if (fvm_styxrpc_playback_scene(playback, &context, &root))
                {
                    fvm_styxrpc_player_backtrace(context, 0, NULL);
                }
                fputs("flashvm_styx_player: owner dispatch failed\n", stderr);
            }
            return presentation < 0;
        }
        if (fvm_styxrpc_playback_clock(playback, &current_period, &current_schedule) &&
            (current_period != period || current_schedule != events.schedule))
        {
            wait_ms = 0;
        }
        /* [GC:] EN: A pending renderer or input source will wake the owner.
         * Recheck after present so a completed render cannot lose the idle turn.
         * RU: Ожидаемый показ или ввод разбудит владельца. Проверить после
         * показа, чтобы при его завершении не потерять свободный проход. */
        if (events.gc_followup && !fvm_paired_view_busy(view))
        {
            wait_ms = 0;
        }
        if (fvm_paired_audio_poll(audio, playback, &wait_ms) != FVM_OK)
        {
            fputs("flashvm_styx_player: audio queue dispatch failed\n", stderr);
            return 1;
        }
        if (fvm_paired_microphone_poll(microphone, playback, &wait_ms) != FVM_OK)
        {
            fputs("flashvm_styx_player: microphone dispatch failed\n", stderr);
            return 1;
        }
        if (fvm_paired_camera_poll(camera, playback, &wait_ms) != FVM_OK)
        {
            fputs("flashvm_styx_player: camera dispatch failed\n", stderr);
            return 1;
        }
        advanced = 0;
        fvm_paired_view_input_epoch(view, playback->scene_epoch);
        if (fvm_paired_route_poll(input, view, playback, &wait_ms, &advanced) != FVM_OK)
        {
            fputs("flashvm_styx_player: input dispatch failed\n", stderr);
            return 1;
        }
        if (advanced)
        {
            fvm_paired_view_invalidate(view);
            events.due = 0;
        }
        presentation = fvm_paired_view_wait(view, wait_ms);
        if (presentation <= 0)
        {
            return presentation < 0;
        }
        if (!styxrpc_server_step_for(server, presentation == 2 ? wait_ms : 0))
        {
            return 0;
        }
    }
}
