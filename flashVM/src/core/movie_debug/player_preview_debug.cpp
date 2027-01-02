/* Copyright (c) 2026 bhgv
 * EN: Expose the local debug guest's copied mailbox to the paired window's ActionScript.
 * RU: Предоставить ActionScript парного окна копии из очереди локальной отлаживаемой VM.
 */
#include "flashvm/movie_preview.h"
#include "player_preview_debug_state.hpp"
#include "preview_jobs.hpp"
#include "../source_debug_constants.h"
#include "../string_internal.hpp"
#include "../debug_watch_mailbox.hpp"
#include "flashvm/gc_roots.h"
#include "flashvm/userdata.h"
#include <cstdio>
#include <cstring>
#include <climits>
#include <new>
#include <zlib.h>


/* [GC:] EN/RU: See player_preview_debug_state.hpp. / См. player_preview_debug_state.hpp. */
void fvm_paired_relinquish_debug(MovieDebug &movie)
{
    if (movie.sync)
    {
        fvm_port_sync_lock(movie.sync);
        const bool last = --movie.owners == 0;
        fvm_port_sync_unlock(movie.sync);
        if (!last)
        {
            return;
        }
        fvm_port_sync_destroy(movie.sync);
    }
    fvm_debug_tasks_destroy(movie.tasks);
    delete &movie;
}

namespace
{

/* EN: Wake the guest from a timer or breakpoint and request cancellation.
 * RU: Разбудить гостя между тактами или на остановке и запросить отмену. */
void release_movie(void *borrowed)
{
    MovieDebug *movie = static_cast<MovieDebug *>(borrowed);
    if (movie->sync)
    {
        fvm_port_sync_lock(movie->sync);
        movie->cancel = true;
        movie->notice = 0;
        movie->notice_state = 0;
        fvm_debug_tasks_set_notice(movie->tasks, 0, 0);
        fvm_port_sync_signal_all(movie->sync);
        fvm_port_sync_unlock(movie->sync);
    }
}


/* EN: Retire the AS holder independently of the guest's shutdown.
 * RU: Освободить дескриптор AS независимо от завершения гостя. */
void destroy_movie(void *borrowed)
{
    MovieDebug *movie = static_cast<MovieDebug *>(borrowed);
    release_movie(movie);
    fvm_paired_relinquish_debug(*movie);
}


#include "player_preview_debug_poll.inc"


#include "player_preview_debug_points.inc"


/* EN: Arm a pause or act on the stop token the caller actually saw.
 * RU: Запросить паузу либо выполнить команду для показанного номера остановки. */
FVM_Result control(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    bool accepted = false;
    fvm_port_sync_lock(movie.sync);
    if (!movie.cancel && !movie.failed &&
        (argc == 1 || argc == 2) && args[0].type == FVM_VALUE_NUMBER)
    {
        const double command = args[0].number;
        const double token = argc == 2 && args[1].type == FVM_VALUE_NUMBER ? args[1].number : 0;
        const bool resumable = command == MovieContinue || command == MovieStep ||
            command == MovieNext || command == MovieFinish || command == MovieSourceStep ||
            command == MovieSourceNext || command == MovieSourceFinish;
        if (command == MoviePauseAll || command == MovieContinueAll)
        {
            const bool pause = command == MoviePauseAll;
            fvm_debug_tasks_group(movie.tasks, pause);
            if (pause && !movie.sample.stopped && movie.command == MovieIdle)
            {
                movie.command = MoviePause;
            }
            else if (!pause)
            {
                movie.command = movie.sample.stopped ? MovieContinue : MovieIdle;
            }
            fvm_port_sync_signal_all(movie.sync);
            accepted = true;
        }
        else if ((command == MoviePause || resumable) && token >= 0 && token <= 2147483647.0)
        {
            static const FVM_DebugTaskCommand commands[] = {FVM_DEBUG_TASK_IDLE, FVM_DEBUG_TASK_PAUSE,
                FVM_DEBUG_TASK_RESUME, FVM_DEBUG_TASK_STEP, FVM_DEBUG_TASK_NEXT, FVM_DEBUG_TASK_FINISH,
                FVM_DEBUG_TASK_SOURCE_STEP, FVM_DEBUG_TASK_SOURCE_NEXT, FVM_DEBUG_TASK_SOURCE_FINISH};
            const unsigned long stop = static_cast<unsigned long>(token);
            const int worker = stop == token ? fvm_debug_task_command(movie.tasks, commands[static_cast<int>(command)], stop, 0) : 0;
            accepted = worker > 0;
            if (worker < 0 && movie.command == MovieIdle &&
                ((!movie.sample.stopped && command == MoviePause) ||
                 (movie.sample.stopped && resumable && token == movie.sample.stop)))
            {
                movie.command = static_cast<MovieCommand>(command);
                fvm_port_sync_signal_all(movie.sync);
                accepted = true;
            }
        }
    }
    fvm_port_sync_unlock(movie.sync);
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}


/* EN: Copy pointer input for the guest thread. Coalesce adjacent hover events
 * and keep a release even when a handler pauses with the button held.
 * RU: Копировать указатель потоку гостя. Объединять соседние движения
 * и сохранять отпускание, даже если нажатие остановило обработчик. */
FVM_Result pointer(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    fvm_value_boolean(out, false);
    if (argc != 3 || args[0].type != FVM_VALUE_NUMBER ||
        args[1].type != FVM_VALUE_NUMBER || args[2].type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double phase = args[0].number;
    if (phase != FVM_MOUSE_EVENT_MOVE && phase != FVM_MOUSE_EVENT_DOWN && phase != FVM_MOUSE_EVENT_UP)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const MoviePointer event = {static_cast<FVM_MouseEventType>(phase), args[1].number, args[2].number};
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    fvm_port_sync_lock(movie.sync);
    const bool alive = !movie.cancel && !movie.failed;
    if (alive && (!movie.sample.stopped || phase == FVM_MOUSE_EVENT_UP))
    {
        if (movie.input_count && phase == FVM_MOUSE_EVENT_MOVE &&
            movie.input[movie.input_count - 1].phase == FVM_MOUSE_EVENT_MOVE)
        {
            movie.input[movie.input_count - 1] = event;
        }
        else if (movie.input_count < FVM_DEBUG_MOVIE_INPUT_CAPACITY)
        {
            movie.input[movie.input_count++] = event;
        }
        else if (phase == FVM_MOUSE_EVENT_UP)
        {
            movie.input[movie.input_count - 1] = event;
        }
        fvm_port_sync_signal_all(movie.sync);
    }
    fvm_port_sync_unlock(movie.sync);
    fvm_value_boolean(out, alive);
    return FVM_OK;
}


#include "player_preview_scene_command.inc"
#include "attached_scene_image.inc"
#include "player_preview_watch.inc"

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
    if (argc < 2 || argc > 4 || args[1].type != FVM_VALUE_NUMBER ||
        (args[1].number != 0 && !(args[1].number >= 1 && args[1].number <= 60)) ||
        (argc == 4 && args[3].type != FVM_VALUE_BOOLEAN) ||
        fvm_execution_get_options(owner, &execution) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    MovieDebug *movie = new (std::nothrow) MovieDebug();
    bool copied = false;
    try
    {
        copied = movie && fvm_paired_preview_bytes(args[0], movie->swf);
        if (copied)
        {
            movie->font.capture(*owner);
        }
        if (copied && argc >= 3)
        {
            copied = fvm_paired_hex_bytes(args[2], FVM_SWD_MAX_BYTES, movie->symbols);
            if (copied)
            {
                movie->abc_index = movie->abc.read(movie->symbols);
            }
        }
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
    movie->start_at_source = argc == 4 ? args[3].boolean != 0 : !movie->symbols.empty();
    movie->mode = execution.mode;
    movie->requested_rate = args[1].number;
    movie->tasks = fvm_debug_tasks_create();
    movie->sync = fvm_port_sync_create();
    movie->owners = 2;
    movie->notice = owner->async_setup.notify;
    movie->notice_state = owner->async_setup.state;
    fvm_debug_tasks_set_notice(movie->tasks, movie->notice, movie->notice_state);
    if (!movie->sync || !movie->tasks || !fvm_preview_start(*owner->runtime, fvm_paired_run_debug_movie, movie))
    {
        --movie->owners;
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
        result = fvm_object_define_method_rooted(owner, handle.object, "selectTask", select_task, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "watchPage", watch_page, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "pollWatchPage", poll_watch_page, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "setWatchValue", watch_value, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "pollWatchValue", poll_watch_value, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "point", source_point, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "pointer", pointer, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "scene", scene_command, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "close", close, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_debug_asset_reply_install(owner, handle.object, movie);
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
FVM_Result fvm_paired_debug_movie_install(FVM_Context *context, FVM_Object *input)
{
    const FVM_Result result = fvm_object_define_method_rooted(context, input, "openMovieDebug", open, 0, 0);
    return result == FVM_OK ?
        fvm_object_define_method_rooted(context, input, "setMovieSceneImage", scene_image, 0, 0) : result;
}


/* EN: Install the same isolated debugger factory on the paired terminal.
 * RU: Установить тот же изолированный запуск отладчика на парном терминале. */
FVM_Result fvm_paired_debug_terminal_install(FVM_Context *context, FVM_Object *terminal)
{
    return fvm_object_define_method_rooted(context, terminal, "openMovieDebug", open, 0, 0);
}


/* [GC:] EN/RU: See preview_jobs.hpp. / См. preview_jobs.hpp. */
bool fvm_debug_preview_leaf_release(const FVM_Object &object)
{
    return object.release_resource == destroy_movie;
}


/* EN: Match an allowed guest method by callback address, independent of script properties.
 * RU: Сопоставить разрешённый метод гостя по адресу независимо от свойств скрипта. */
FVM_NativeFunction fvm_paired_debug_movie_callback(const char *name)
{
    struct Method
    {
        const char *name;         /* Exact native guest method name. */
        FVM_NativeFunction call;  /* Recognized mailbox callback. */
    };
    const Method methods[] = {
        {"tick", poll}, {"close", close}, {"pointer", pointer},
        {"point", source_point}, {"control", control}, {"pollWatchPage", poll_watch_page},
        {"selectTask", select_task}, {"pollWatchValue", poll_watch_value}
    };
    for (size_t i = 0; i < sizeof(methods) / sizeof(*methods); ++i)
    {
        if (std::strcmp(name, methods[i].name) == 0)
        {
            return methods[i].call;
        }
    }
    return 0;
}
