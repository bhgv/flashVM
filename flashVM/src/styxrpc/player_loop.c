/* Copyright (c) 2026 bhgv
 * EN: Schedule wire, window and ActionScript owner work independently of the SWF clock.
 * RU: Планирование ввода, транспорта и задач ActionScript независимо от кадров SWF.
 */
#include "player_loop.h"
#include "playback_clock.h"
#include "flashvm/gc.h"
#include "flashvm/crash.h"
#include "flashvm/exception.h"
#include "flashvm/timers.h"
#include "../gc/background/background.h"
#include "../standard/async_worker.h"
#include "../../ports/monotonic_port.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>


/* EN: Owner observations since the last run of the event-driven AS handler.
 * RU: Состояние владельца с последнего вызова обработчика AS. */
typedef struct PlayerEvents
{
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
    double due;                  /* AS deadline, or negative until new work arrives. */
} PlayerEvents;


#define PLAYER_TRACE_TEXT 512U /* Limit a borrowed text field in a diagnostic. */
#define PLAYER_TRACE_FRAMES 32U /* Limit the terminal report, independently of retained data. */


/* EN: Print bounded text borrowed from the VM without evaluating AS properties.
 * RU: Напечатать ограниченную строку VM без вычисления свойств AS. */
static void fault_text(const char *text, size_t size)
{
    size_t i;
    for (i = 0; i < size && i < PLAYER_TRACE_TEXT; ++i)
    {
        const unsigned char value = (unsigned char)text[i];
        fputc(value >= 32 && value != 127 ? value : ' ', stderr);
    }
    if (i < size)
    {
        fputs("…", stderr);
    }
}


/* EN: Name the status without invoking conversions in the failing context.
 * RU: Дать имя статусу без преобразований в ошибочном контексте. */
static const char *fault_status(FVM_Result result)
{
    switch (result)
    {
    case FVM_INVALID_ARGUMENT:
        return "invalid argument";
    case FVM_NOT_FOUND:
        return "entry not found";
    case FVM_OUT_OF_MEMORY:
        return "out of memory";
    case FVM_UNSUPPORTED:
        return "unsupported operation";
    case FVM_EXCEPTION:
        return "exception";
    default:
        return "execution failed";
    }
}


/* EN: Print the current failure's copied frames after it escapes the AS owner.
 * RU: Напечатать копии кадров ошибки, вышедшей из владельца AS. */
static void action_backtrace(FVM_Context *context)
{
    size_t count, i;
    FVM_Result result, diagnostic;
    FVM_ExceptionInfo info;
    FVM_Value thrown;
    if (fvm_crash_info(context, &count, &result, &diagnostic) != FVM_OK)
    {
        return;
    }
    fprintf(stderr, "FlashVM: uncaught ActionScript error (%s, status %d)", fault_status(result), (int)result);
    if (fvm_exception_info(context, &info) == FVM_OK && info.message[0])
    {
        fputs(": ", stderr);
        fault_text(info.message, strlen(info.message));
    }
    else if (fvm_exception_get(context, &thrown) == FVM_OK && thrown.type == FVM_VALUE_STRING)
    {
        fputs(": ", stderr);
        fault_text(thrown.string, fvm_value_string_size(&thrown));
    }
    fputs("\nBacktrace:\n", stderr);
    for (i = 0; i < count && i < PLAYER_TRACE_FRAMES; ++i)
    {
        FVM_CrashFrame frame;
        FVM_CrashEngine engine = FVM_CRASH_ENGINE_INTERPRETER;
        const char *mode;
        if (fvm_crash_frame(context, i, &frame) != FVM_OK)
        {
            break;
        }
        fputs("  at ", stderr);
        fault_text(frame.function, frame.function_size);
        if (frame.source_size)
        {
            fputs(" in ", stderr);
            fault_text(frame.source, frame.source_size);
            if (frame.line)
            {
                fprintf(stderr, ":%lu", frame.line);
            }
        }
        fvm_crash_frame_engine(context, i, &engine);
        mode = engine == FVM_CRASH_ENGINE_JIT ? "JIT" :
            engine == FVM_CRASH_ENGINE_NATIVE ? "native attachment" : "interpreted";
        fprintf(stderr, " (AVM1 +%lu, %s)\n", frame.offset, mode);
    }
    if (i < count)
    {
        fputs("  ...\n", stderr);
    }
    fflush(stderr);
    fvm_crash_clear(context);
}


/* [GC:] EN: Opt the hosted window script into reclaimable temporary strings.
 * The host stores no borrowed script strings across turns.
 * RU: Включить сбор временных строк у оконного скрипта. Хост не держит
 * заимствованные строки скрипта между проходами. */
static FVM_Result enable_window_strings(FVM_Context *context)
{
    FVM_Value input, enabled;
    if (fvm_get_global(context, "hostInput", &input) == FVM_OK && input.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, input.object, "enabled", &enabled) == FVM_OK &&
        enabled.type == FVM_VALUE_BOOLEAN && enabled.boolean)
    {
        return fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED);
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
    double now;
    unsigned long activity;
    unsigned long publications;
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
        result = enable_window_strings(context);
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
    if (events->movie != events->schedule || events->input != activity || delivered ||
        events->publications != publications ||
        events->port != terminal->port || events->incoming != terminal->size ||
        events->writable != terminal->writable || (events->due >= 0 && events->due <= now))
    {
        result = fvm_object_call(context, root, "onTerminalEvent", 0, NULL, &work);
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
        events->port = terminal->port;
        events->incoming = terminal->size;
        events->writable = terminal->writable;
        events->due = -1;
        if (work.type == FVM_VALUE_NUMBER && work.number >= 0 && work.number <= INT_MAX)
        {
            events->due = now + work.number;
        }
    }
    if (events->due >= 0)
    {
        limit_wait(wait_ms, events->due - now);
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
static int advance(FVM_StyxRpcPlayback *playback, double *deadline, unsigned long *previous,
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
                action_backtrace(context);
            }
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
    StyxRpcTerminal *terminal, const volatile sig_atomic_t *stopping)
{
    unsigned long previous = 0;
    double deadline = 0;
    PlayerEvents events;
    memset(&events, 0, sizeof(events));
    events.view = view;
    events.terminal = terminal;
    events.due = -1;
    for (;;)
    {
        int wait_ms = -1;
        int advanced = 0;
        int presentation;
        double period;
        FVM_Context *context;
        FVM_Object *root;
        if (stopping && __atomic_load_n(stopping, __ATOMIC_ACQUIRE))
        {
            return 0;
        }
        if (!advance(playback, &deadline, &previous, &wait_ms, &advanced))
        {
            return 1;
        }
        fvm_styxrpc_playback_clock(playback, &period, &events.schedule);
        events.wait = &wait_ms;
        if (fvm_styxrpc_playback_scene(playback, &context, &root))
        {
            fvm_crash_clear(context);
        }
        presentation = fvm_paired_view_step(view, playback, dispatch, &events, advanced, &wait_ms);
        if (presentation <= 0)
        {
            if (presentation < 0)
            {
                if (fvm_styxrpc_playback_scene(playback, &context, &root))
                {
                    action_backtrace(context);
                }
                fputs("flashvm_styx_player: owner dispatch failed\n", stderr);
            }
            return presentation < 0;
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
