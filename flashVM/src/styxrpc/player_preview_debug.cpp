/* Copyright (c) 2026 bhgv
 * EN: Hold a debugged SWF on its own VM thread while the IDE exchanges copied state.
 * RU: Удерживать отлаживаемый SWF в отдельном потоке VM, передавая IDE копии состояния.
 */
#include "player_preview.h"
#include "player_preview_bytes.hpp"
#include "../../ports/channel_sync.h"
#include "../../ports/thread_port.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc_roots.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "flashvm/timers.h"
#include "flashvm/userdata.h"
#include <cstring>
#include <new>

extern "C" {
#include "managed_values.h"
#include "playback_debug.h"
}

namespace
{


/* EN: Share only bytes, commands and snapshots. The native thread owns its VM.
 * RU: Передавать только байты, команды и снимки. VM принадлежит нативному потоку. */
struct MovieDebug
{
    FVM_PortSync *sync;                     /* Latch for the copied fields below. */
    FVM_PortThread *thread;                 /* Owned, joined before destruction. */
    fvm_detail::vector<unsigned char> swf;  /* Owned, immutable after thread start. */
    FVM_ExecutionMode mode;                 /* Copied display VM dispatch preference. */
    unsigned long period;                   /* Guest frame interval, milliseconds. */
    PlaybackTaskCommand command;            /* Single command consumed at a safe point. */
    PlaybackDebug sample;                   /* Bounded copy of the current stop. */
    bool cancel;                            /* Always releases a held breakpoint. */
    bool failed;                            /* Guest startup or execution failed. */
};


/* EN: Wake the guest from a tick or breakpoint, join it and retire the handle.
 * RU: Разбудить гостя между тактами или на остановке, дождаться и удалить дескриптор. */
void release_movie(void *borrowed)
{
    MovieDebug *movie = static_cast<MovieDebug *>(borrowed);
    if (movie->thread)
    {
        fvm_port_sync_lock(movie->sync);
        movie->cancel = true;
        fvm_port_sync_signal_all(movie->sync);
        fvm_port_sync_unlock(movie->sync);
        fvm_port_thread_join(movie->thread);
        movie->thread = 0;
    }
}


/* EN: Retire an AS handle's holder after its independent guest has finished.
 * RU: Освободить держатель дескриптора AS после завершения независимого гостя. */
void destroy_movie(void *borrowed)
{
    MovieDebug *movie = static_cast<MovieDebug *>(borrowed);
    release_movie(movie);
    if (movie->sync)
    {
        fvm_port_sync_destroy(movie->sync);
    }
    delete movie;
}


/* EN: Copy the stopped activation before waiting for a matching editor command.
 * RU: Скопировать остановленный кадр вызова и дождаться команды редактора. */
FVM_Result breakpoint(FVM_Context *context, const FVM_DebugBreakpoint *point, void *borrowed)
{
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    PlaybackDebug copied = {};
    copied.stop = movie.sample.stop + 1;
    if (!fvm_styxrpc_debug_capture(&copied, context, point))
    {
        return FVM_ERROR;
    }
    copied.stopped = 1;
    fvm_port_sync_lock(movie.sync);
    movie.sample = copied;
    movie.command = PLAYBACK_TASK_IDLE;
    while (!movie.cancel && movie.command == PLAYBACK_TASK_IDLE)
    {
        fvm_port_sync_wait(movie.sync);
    }
    const bool closing = movie.cancel;
    const PlaybackTaskCommand command = movie.command;
    movie.sample.stopped = 0;
    movie.command = PLAYBACK_TASK_IDLE;
    fvm_port_sync_unlock(movie.sync);
    if (closing)
    {
        return FVM_ERROR;
    }
    if (command == PLAYBACK_TASK_STEP)
    {
        return fvm_debug_step_action(context);
    }
    if (command == PLAYBACK_TASK_NEXT)
    {
        return fvm_debug_next_action(context);
    }
    return FVM_OK;
}


/* EN: Establish a standard AVM1 guest on this thread, stop at its first
 * action and advance one frame at a time until the AS handle closes.
 * RU: Запустить стандартную AVM1 в этом потоке, остановить перед первым
 * действием и проигрывать по одному кадру до закрытия дескриптора AS. */
void run(void *borrowed)
{
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    FVM_Config config;
    fvm_config_init(&config);
    config.instruction_limit = 500000UL;
    bool ok = fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_load_memory(context, movie.swf.begin(), movie.swf.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_execution_set_mode(context, movie.mode, 0) == FVM_OK &&
        fvm_debug_set_breakpoint_handler(context, breakpoint, &movie) == FVM_OK &&
        fvm_debug_step_action(context) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK;
    while (ok)
    {
        fvm_port_sync_lock(movie.sync);
        const bool cancelled = movie.cancel;
        const bool pause = movie.command == PLAYBACK_TASK_PAUSE;
        movie.command = PLAYBACK_TASK_IDLE;
        fvm_port_sync_unlock(movie.sync);
        if (cancelled)
        {
            break;
        }
        unsigned int delivered;
        ok = (!pause || fvm_debug_step_action(context) == FVM_OK) &&
            fvm_timers_poll(context, &delivered) == FVM_OK &&
            fvm_movieclip_advance(context, root, 1) == FVM_OK;
        fvm_port_sync_lock(movie.sync);
        if (!movie.cancel && movie.command == PLAYBACK_TASK_IDLE && ok)
        {
            ok = fvm_port_sync_wait_ms(movie.sync, movie.period) != 0;
        }
        fvm_port_sync_unlock(movie.sync);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    fvm_port_sync_lock(movie.sync);
    movie.failed = !ok && !movie.cancel;
    fvm_port_sync_unlock(movie.sync);
}


/* EN: Publish a copied snapshot to the owner without holding the native latch during allocation.
 * RU: Опубликовать копию снимка владельцу без удержания нативной блокировки при выделении памяти. */
FVM_Result poll(FVM_Context *owner, FVM_Object *handle, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *borrowed)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    fvm_port_sync_lock(movie.sync);
    const bool ok = !movie.cancel && !movie.failed;
    const PlaybackDebug copied = movie.sample;
    fvm_port_sync_unlock(movie.sync);
    FVM_Value report;
    const char *text = copied.stopped ? copied.snapshot : "Running";
    const size_t size = copied.stopped ? copied.length : 7;
    const FVM_Result result = fvm_styxrpc_return_text(owner, text, size, &report);
    fvm_value_boolean(out, ok);
    return result == FVM_OK ? fvm_object_set(owner, handle, "debugText", &report) : result;
}


/* EN: Queue a pause or one command for the currently held activation.
 * RU: Поставить в очередь паузу либо одну команду для удерживаемого кадра вызова. */
FVM_Result control(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    bool accepted = false;
    fvm_port_sync_lock(movie.sync);
    if (!movie.cancel && !movie.failed && movie.command == PLAYBACK_TASK_IDLE &&
        argc == 1 && args[0].type == FVM_VALUE_NUMBER)
    {
        const double command = args[0].number;
        if ((!movie.sample.stopped && command == PLAYBACK_TASK_PAUSE) ||
            (movie.sample.stopped && (command == PLAYBACK_TASK_RESUME ||
                command == PLAYBACK_TASK_STEP || command == PLAYBACK_TASK_NEXT)))
        {
            movie.command = (PlaybackTaskCommand)command;
            fvm_port_sync_signal_all(movie.sync);
            accepted = true;
        }
    }
    fvm_port_sync_unlock(movie.sync);
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}


/* EN: Close this exact debug guest. The handle can then be collected independently.
 * RU: Закрыть конкретного гостя отладки. Дескриптор затем освобождается отдельно. */
FVM_Result close(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *, FVM_Value *out, void *borrowed)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    release_movie(borrowed);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* [GC:] EN: Copy the SWF and execution mode, start its thread, and adopt it into a rooted AS handle.
 * RU: Скопировать SWF и режим исполнения, запустить поток и привязать его к удержанному дескриптору AS. */
FVM_Result open(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    FVM_ExecutionOptions execution;
    execution.struct_size = sizeof(execution);
    if (argc != 2 || args[1].type != FVM_VALUE_NUMBER || !(args[1].number >= 1 && args[1].number <= 60) ||
        fvm_execution_get_options(owner, &execution) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    MovieDebug *movie = new (std::nothrow) MovieDebug();
    bool copied = false;
    try
    {
        copied = movie && fvm_paired_preview_bytes(args[0], movie->swf);
    }
    catch (const std::bad_alloc &)
    {
        copied = false;
    }
    if (!copied)
    {
        delete movie;
        return FVM_OK;
    }
    movie->mode = execution.mode;
    movie->period = (unsigned long)(1000 / args[1].number);
    movie->sync = fvm_port_sync_create();
    movie->thread = movie->sync ? fvm_port_thread_start(run, movie) : 0;
    if (!movie->thread)
    {
        destroy_movie(movie);
        return FVM_OK;
    }
    FVM_GCRootScope *roots;
    FVM_Result result = fvm_gc_roots_begin(owner, &roots);
    if (result != FVM_OK)
    {
        destroy_movie(movie);
        return result;
    }
    FVM_Value handle;
    fvm_value_undefined(&handle);
    result = fvm_object_create(owner, &handle.object);
    if (result == FVM_OK)
    {
        handle.type = FVM_VALUE_OBJECT;
        result = fvm_gc_roots_add(roots, &handle);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "tick", poll, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "control", control, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "close", close, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_userdata_attach(owner, handle.object, movie, destroy_movie);
    }
    if (result == FVM_OK)
    {
        *out = handle;
    }
    else
    {
        destroy_movie(movie);
    }
    fvm_gc_roots_end(roots);
    return result;
}
}


/* EN/RU: See player_preview.h. / См. player_preview.h. */
extern "C" FVM_Result fvm_paired_debug_movie_install(FVM_Context *context, FVM_Object *input)
{
    return fvm_object_define_method_rooted(context, input, "openMovieDebug", open, 0, 0);
}
