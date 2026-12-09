/* Copyright (c) 2026 bhgv
 * EN: Expose the local debug guest's copied mailbox to the paired window's ActionScript.
 * RU: Предоставить ActionScript парного окна копии из очереди локальной отлаживаемой VM.
 */
#include "flashvm/movie_preview.h"
#include "player_preview_debug_state.hpp"
#include "../source_debug_constants.h"
#include "../string_internal.hpp"
#include "flashvm/gc_roots.h"
#include "flashvm/userdata.h"
#include <cstdio>
#include <cstring>
#include <climits>
#include <new>
#include <zlib.h>

namespace
{

/* EN: Wake the guest from a tick or breakpoint, join it and retire the handle.
 * RU: Разбудить гостя между тактами или на остановке, дождаться и удалить дескриптор. */
void release_movie(void *borrowed)
{
    MovieDebug *movie = static_cast<MovieDebug *>(borrowed);
    if (movie->thread)
    {
        fvm_port_sync_lock(movie->sync);
        movie->cancel = true;
        fvm_debug_tasks_cancel(movie->tasks);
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
    fvm_debug_tasks_destroy(movie->tasks);
    delete movie;
}


/* EN: Publish a number on the editor's exact guest handle.
 * RU: Опубликовать числовое поле дескриптора редактора. */
FVM_Result number(FVM_Context *context, FVM_Object *handle, const char *name, double value)
{
    FVM_Value field;
    fvm_value_number(&field, value);
    return fvm_object_set(context, handle, name, &field);
}


/* EN: Poll without inspecting the guest heap. Hold the latch only for native copies.
 * RU: Опросить без чтения кучи гостя. Держать блокировку только на время нативных копий. */
FVM_Result poll(FVM_Context *owner, FVM_Object *handle, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *borrowed)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    fvm_detail::vector<unsigned char> pixels;
    fvm_detail::vector<char> scene_info;
    char trace[FVM_PAIRED_TRACE_BYTES];
    size_t trace_size = 0;
    fvm_port_sync_lock(movie.sync);
    const bool alive = !movie.cancel && !movie.failed;
    const bool ready = movie.ready;
    const char *failure = movie.failure;
    FVM_DebugTaskView tasks;
    fvm_debug_tasks_read(movie.tasks, &tasks);
    const char timeline = movie.sample.stopped ? 's' : movie.command == MoviePause ? 'p' : 'r';
    const FVM_DebugSnapshot &copied = tasks.selected ? tasks.stop : movie.sample;
    const unsigned long unit = tasks.selected ? tasks.unit : movie.source_unit;
    const unsigned long line = tasks.selected ? tasks.line : movie.source_line;
    const FVM_DebugSnapshot sample = copied;
    const MoviePoint point = movie.point;
    const unsigned long frame = movie.frame;
    const unsigned width = movie.width;
    const unsigned height = movie.height;
    const unsigned long trace_revision = movie.trace_revision;
    const unsigned long scene_revision = movie.scene_revision;
    const unsigned long scene_ack = movie.scene_ack;
    if (scene_revision != movie.seen_scene)
    {
        try
        {
            scene_info = movie.scene_info;
        }
        catch (const std::bad_alloc &)
        {
            fvm_port_sync_unlock(movie.sync);
            return FVM_OUT_OF_MEMORY;
        }
    }
    if (trace_revision != movie.seen_trace)
    {
        trace_size = movie.trace_size;
        std::memcpy(trace, movie.trace, trace_size);
    }
    if (alive)
    {
        pixels.swap(movie.pixels);
    }
    fvm_port_sync_unlock(movie.sync);

    FVM_Result result = fvm_debug_asset_poll(owner, handle, movie);
    if (result == FVM_OK && trace_revision != movie.seen_trace)
    {
        result = fvm_paired_movie_text(owner, handle, "output", trace, trace_size);
        if (result == FVM_OK)
        {
            movie.seen_trace = trace_revision;
        }
    }
    if (result == FVM_OK && !pixels.empty())
    {
        result = fvm_paired_movie_pixels(owner, handle, width, height, pixels);
    }
    if (result == FVM_OK && scene_revision != movie.seen_scene)
    {
        result = fvm_paired_movie_text(owner, handle, "debugScene", scene_info.begin(), scene_info.size());
        if (result == FVM_OK)
        {
            result = number(owner, handle, "debugSceneRevision", scene_revision);
            movie.seen_scene = scene_revision;
        }
    }
    if (result == FVM_OK && scene_ack != movie.seen_scene_ack)
    {
        result = number(owner, handle, "debugSceneAck", scene_ack);
        if (result == FVM_OK)
        {
            movie.seen_scene_ack = scene_ack;
        }
    }
    if (result == FVM_OK && ready)
    {
        result = number(owner, handle, "frame", frame);
    }
    if (result == FVM_OK && point.ack)
    {
        result = number(owner, handle, "debugPointStatus", point.status);
        if (result == FVM_OK)
        {
            result = number(owner, handle, "debugPointAck", point.ack);
        }
    }
    if (result == FVM_OK)
    {
        char rows[64 + FVM_ASYNC_MAX_TASKS * 32];
        size_t used = std::sprintf(rows, "%lu\n0 %c", tasks.selected, timeline);
        for (unsigned int i = 0; i < tasks.count; ++i)
        {
            used += std::sprintf(rows + used, "\n%lu %c", tasks.rows[i].id, tasks.rows[i].state);
        }
        result = fvm_paired_movie_text(owner, handle, "debugTasks", rows, used);
    }
    if (result == FVM_OK)
    {
        const char *status = ready ? "Running" : "Starting";
        if (!alive)
        {
            status = failure ? failure : "Movie execution ended";
        }
        if (alive && tasks.selected && !tasks.live)
        {
            status = "Task finished";
        }
        if (sample.stopped)
        {
            status = sample.snapshot;
        }
        if (movie.seen_task != tasks.selected || movie.seen_stop != sample.stop || movie.seen_stopped != (sample.stopped != 0) || !sample.stopped)
        {
            result = fvm_paired_movie_text(owner, handle, "debugText", status,
                sample.stopped ? sample.length : std::strlen(status));
            if (result == FVM_OK)
            {
                result = number(owner, handle, "debugStop", sample.stopped ? sample.stop : 0);
            }
            if (result == FVM_OK)
            {
                result = number(owner, handle, "debugUnit", sample.stopped ? unit : 0);
            }
            if (result == FVM_OK)
            {
                result = number(owner, handle, "debugLine", sample.stopped ? line : 0);
            }
            if (result == FVM_OK)
            {
                movie.seen_task = tasks.selected;
                movie.seen_stop = sample.stop;
                movie.seen_stopped = sample.stopped != 0;
            }
        }
    }
    fvm_value_boolean(out, alive && result == FVM_OK);
    return result;
}


/* EN: Queue a source breakpoint command; the owning VM acknowledges it in tick.
 * RU: Поставить в очередь точку исходника; её владелец подтверждает команду в tick. */
FVM_Result source_point(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    fvm_value_boolean(out, false);
    if ((argc != 3 && argc != 4) || (argc == 4 && args[3].type != FVM_VALUE_STRING) ||
        args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_NUMBER ||
        args[2].type != FVM_VALUE_NUMBER || !(args[0].number >= 1 && args[0].number <= FVM_SWD_COORDINATE_MAX) ||
        !(args[1].number >= 1 && args[1].number <= FVM_SWD_COORDINATE_MAX) ||
        (args[2].number != 0 && args[2].number != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned long unit = static_cast<unsigned long>(args[0].number);
    const unsigned long line = static_cast<unsigned long>(args[1].number);
    if (unit != args[0].number || line != args[1].number)
    {
        return FVM_INVALID_ARGUMENT;
    }
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    fvm_port_sync_lock(movie.sync);
    const bool accepted = !movie.cancel && !movie.failed && !movie.point.pending;
    if (accepted)
    {
        movie.point.unit = unit;
        movie.point.line = line;
        movie.point.enabled = args[2].number != 0;
        movie.point.condition_size = argc == 4 ? fvm_value_string_size(args + 3) : 0;
        if (movie.point.condition_size > FVM_DEBUG_CONDITION_MAX)
        {
            movie.point.status = FVM_INVALID_ARGUMENT;
            ++movie.point.ack;
        }
        else
        {
            if (movie.point.condition_size)
            {
                std::memcpy(movie.point.condition, args[3].string, movie.point.condition_size);
            }
            movie.point.condition[movie.point.condition_size] = 0;
            movie.point.pending = true;
        }
        fvm_port_sync_signal_all(movie.sync);
    }
    fvm_port_sync_unlock(movie.sync);
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}


/* EN: Select a worker by exact numeric ID, or zero for the timeline.
 * RU: Выбрать поток по точному числовому ID либо передать ноль для шкалы времени. */
FVM_Result select_task(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *borrowed)
{
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    bool accepted = false;
    if (argc == 1 && args[0].type == FVM_VALUE_NUMBER &&
        args[0].number >= 0 && args[0].number <= 2147483647.0)
    {
        const unsigned long id = static_cast<unsigned long>(args[0].number);
        accepted = args[0].number == id && fvm_debug_task_select(movie.tasks, id);
    }
    fvm_value_boolean(out, accepted);
    return FVM_OK;
}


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
        !(args[1].number >= 1 && args[1].number <= 60) ||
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
        if (copied && argc >= 3)
        {
            copied = fvm_paired_hex_bytes(args[2], FVM_SWD_MAX_BYTES, movie->symbols);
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
    movie->start_at_source = !movie->symbols.empty() && (argc < 4 || args[3].boolean != 0);
    movie->mode = execution.mode;
    movie->period = (unsigned long)(1000 / args[1].number);
    movie->tasks = fvm_debug_tasks_create();
    movie->sync = fvm_port_sync_create();
    movie->thread = movie->sync && movie->tasks ? fvm_port_thread_start(fvm_paired_run_debug_movie, movie) : 0;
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
        result = fvm_object_define_method_rooted(owner, handle.object, "selectTask", select_task, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "watchPage", watch_page, movie, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "setWatchValue", watch_value, movie, handle.object);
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
