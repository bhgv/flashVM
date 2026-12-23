/* Copyright (c) 2026 bhgv
 * EN: Drive the debug movie on its own VM thread and suspend at rooted AVM1 actions.
 * RU: Исполнять отлаживаемый ролик в его потоке и останавливать на действиях AVM1 с корнями.
 */
#include "player_preview_debug_state.hpp"
#include "../../../ports/monotonic_port.h"
#include "../../gc/background/background.h"
#include "../../jit/mode_internal.hpp"
#include "../source_debug_view.h"
#include "../crash_internal.hpp"
#include "flashvm/property.h"
#include "../../../../common/debug/abc_source.h"
#include <cfloat>
#include <cstdlib>
#include <cstring>

#include <new>

namespace
{

#include "player_preview_watch_edit.inc"

/* EN: Borrow the thread's VM while sampling and wait only on its native mailbox.
 * RU: Заимствовать VM потока при чтении и ждать только сигнала в нативной очереди. */
struct Session
{
    MovieDebug &movie;                              /* Borrowed shared mailbox. */
    PairedMovieGuest guest;                        /* Heap and trace restricted to this thread. */
    FVM_PlayerDebugAssets assets;                  /* Owner-only resource destinations. */
    FVM_PlayerDebugScene scene;                     /* Detached raster and copied live tree. */
    fvm_detail::vector<unsigned char> previous;    /* Last image supplied to the editor. */
    bool enter_source;                             /* Find a mapped line after startup or return. */

    explicit Session(MovieDebug &state) : movie(state), assets(guest, state), enter_source(false) {}
};


/* EN: Replace copied scene rows and pixels only when the view changes. The
 * latch is held. Ownership moves from staging vectors without allocation.
 * RU: Заменить строки дерева и пиксели при изменении вида. Блокировка
 * удерживается. Владение буферами переносится без выделения памяти. */
void commit_scene(Session &session, fvm_detail::vector<char> &rows, fvm_detail::vector<unsigned char> &pixels)
{
    MovieDebug &movie = session.movie;
    if (rows.size() != movie.scene_info.size() ||
        (!rows.empty() && std::memcmp(rows.begin(), movie.scene_info.begin(), rows.size())))
    {
        rows.swap(movie.scene_info);
        ++movie.scene_revision;
    }
    if (!pixels.empty())
    {
        movie.pixels.swap(pixels);
        movie.width = session.guest.surface.width;
        movie.height = session.guest.surface.height;
    }
}


/* EN: Stage changed pixels without lending the displayed buffer to the guest.
 * RU: Подготовить изменившиеся пиксели, сохранив у владельца готовый буфер. */
void changed_pixels(Session &session, fvm_detail::vector<unsigned char> &copy)
{
    fvm_detail::vector<unsigned char> &pixels = session.guest.pixels;
    if (session.previous.size() != pixels.size() ||
        (!pixels.empty() && std::memcmp(session.previous.begin(), pixels.begin(), pixels.size())))
    {
        copy = pixels;
        session.previous.swap(pixels);
    }
}


/* EN: Release the latch during native scene capture and replay. No guest actions run.
 * RU: Снять блокировку на время нативной записи и отрисовки без исполнения действий гостя. */
void apply_scene(Session &session)
{
    MovieDebug &movie = session.movie;
    if (!movie.scene_input.pending)
    {
        return;
    }
    const FVM_DebugSceneInput input = movie.scene_input;
    fvm_port_sync_unlock(movie.sync);
    fvm_detail::vector<char> rows;
    fvm_detail::vector<unsigned char> pixels;
    bool ready = false;
    try
    {
        if (session.scene.apply(session.guest, input) == FVM_OK)
        {
            session.scene.encode(rows);
            if (input.kind != FVM_DEBUG_SCENE_SELECT)
            {
                changed_pixels(session, pixels);
            }
            ready = true;
        }
    }
    catch (const std::bad_alloc &)
    {
    }
    fvm_port_sync_lock(movie.sync);
    if (ready)
    {
        commit_scene(session, rows, pixels);
    }
    movie.scene_input.pending = false;
    ++movie.scene_ack;
}


/* EN: Apply a queued source point with the mailbox locked, on the VM owner only.
 * RU: Применить ожидающую точку под блокировкой очереди только у владельца VM. */
void apply_point(Session &session)
{
    MoviePoint &point = session.movie.point;
    if (point.pending)
    {
        const char *path = session.movie.abc.path(point.unit);
        if (!path && session.movie.symbols.empty() && session.movie.start_at_source && point.unit == 1)
        {
            path = FVM_ABC_IDE_SOURCE;
        }
        if (path && point.enabled && !session.movie.abc.paths.empty() &&
            !fvm_preview_has_abc_line(session.guest.root, path, point.line))
        {
            point.status = FVM_NOT_FOUND;
        }
        else if (path)
        {
            point.status = fvm_debug_tasks_abc_point(session.movie.tasks, session.guest.context,
                path, point.line, point.enabled, point.enabled ? point.condition : 0,
                point.enabled ? point.condition_size : 0);
        }
        else if (!session.movie.abc.paths.empty())
        {
            point.status = FVM_NOT_FOUND;
        }
        else
        {
            point.status = point.enabled && point.condition_size ?
                fvm_debug_set_source_condition(session.guest.context, point.unit, point.line, point.condition,
                    point.condition_size) :
                fvm_debug_set_source_breakpoint(session.guest.context, point.unit, point.line, point.enabled);
        }
        point.pending = false;
        ++point.ack;
    }
}


/* EN: At a rooted action boundary, consume Pause or cancel a running activation.
 * RU: На границе действия с корнями принять Pause или отменить текущий вызов. */
FVM_Result checkpoint(void *borrowed, bool &pause)
{
    Session &session = *static_cast<Session *>(borrowed);
    MovieDebug &movie = session.movie;
    if (!fvm_port_sync_try_lock(movie.sync))
    {
        return FVM_OK;
    }
    const bool closing = movie.cancel;
    if (!closing)
    {
        apply_point(session);
    }
    pause = movie.command == MoviePause;
    if (pause)
    {
        movie.command = MovieIdle;
        session.enter_source = false;
    }
    fvm_port_sync_unlock(movie.sync);
    return closing ? FVM_ERROR : FVM_OK;
}


/* EN: Update the copied output under the latch already held by the caller.
 * RU: Обновить копию вывода под уже удерживаемой блокировкой. */
void copy_trace(Session &session)
{
    MovieDebug &movie = session.movie;
    const PairedMovieGuest &guest = session.guest;
    if (movie.trace_revision != guest.trace_revision)
    {
        std::memcpy(movie.trace, guest.trace, guest.trace_size);
        movie.trace_size = guest.trace_size;
        movie.trace_revision = guest.trace_revision;
    }
}


/* EN: Resume with source stepping when mapped, otherwise use exact AVM1 action boundaries.
 * RU: Применить команду шага по исходнику или по границам действий AVM1. */
FVM_Result resume(Session &session, MovieCommand command)
{
    FVM_Context *context = session.guest.context;
    if (command == MovieSourceStep || command == MovieSourceNext)
    {
        if (fvm_debug_step_source(context, command == MovieSourceNext) == FVM_OK)
        {
            return FVM_OK;
        }
        command = command == MovieSourceStep ? MovieStep : MovieNext;
    }
    if (command == MovieStep)
    {
        return fvm_debug_step_action(context);
    }
    if (command == MovieNext)
    {
        return fvm_debug_next_action(context);
    }
    if (command == MovieFinish || command == MovieSourceFinish)
    {
        const FVM_Result status = fvm_debug_finish_action(context);
        session.enter_source = status == FVM_OK && command == MovieSourceFinish;
        return status == FVM_NOT_FOUND ? FVM_OK : status;
    }
    return FVM_OK;
}


/* EN: Copy locals and stack at a stop before exposing its token. Keep the last
 * completed raster, because the renderer may run getters and alter the stopped context.
 * RU: Скопировать локальные значения и стек перед публикацией номера остановки.
 * Оставить последний готовый растр: отрисовка может вызвать getter и изменить VM. */
FVM_Result breakpoint(FVM_Context *context, const FVM_DebugBreakpoint *point, void *borrowed)
{
    Session &session = *static_cast<Session *>(borrowed);
    MovieDebug &movie = session.movie;
    if (session.enter_source)
    {
        session.enter_source = false;
        if (!point->line && fvm_debug_step_source(context, 0) == FVM_OK)
        {
            return FVM_OK;
        }
    }
    FVM_DebugSourcePosition source;
    const bool mapped = point->line && fvm_debug_current_source(context, &source) == FVM_OK;
    FVM_DebugSnapshot copied = {};
    FVM_DebugWatchIndex index;
    copied.stop = fvm_debug_stop_id(movie.tasks);
    if (!copied.stop || !fvm_debug_capture_snapshot(&copied, context, point, &index))
    {
        return FVM_ERROR;
    }
    copied.stopped = 1;
    fvm_detail::vector<char> scene_rows;
    fvm_detail::vector<unsigned char> scene_pixels;
    if (session.scene.stopped(session.guest) && session.scene.draw(session.guest) == FVM_OK)
    {
        changed_pixels(session, scene_pixels);
    }
    session.scene.encode(scene_rows);
    fvm_port_sync_lock(movie.sync);
    movie.sample = copied;
    movie.watch.pending = 0;
    movie.source_unit = mapped ? source.module_id : 0;
    if (mapped && !movie.source_unit)
    {
        movie.source_unit = movie.abc.unit(source.source, source.source_size);
        if (!movie.source_unit && movie.symbols.empty() && movie.start_at_source &&
            source.source_size == sizeof(FVM_ABC_IDE_SOURCE) - 1 &&
            !std::memcmp(source.source, FVM_ABC_IDE_SOURCE, source.source_size))
        {
            movie.source_unit = 1;
        }
    }
    movie.source_line = mapped ? source.line : 0;
    movie.command = MovieIdle;
    copy_trace(session);
    commit_scene(session, scene_rows, scene_pixels);
    while (!movie.cancel)
    {
        apply_point(session);
        apply_scene(session);
        if (movie.cancel || movie.command != MovieIdle)
        {
            break;
        }
        if (movie.watch.pending)
        {
            movie.watch.accepted = fvm_debug_watch_page(context, &index, &movie.watch.query, &movie.watch.page);
            movie.watch.pending = 0;
            fvm_port_sync_signal_all(movie.sync);
        }
        if (movie.edit.pending)
        {
            FVM_DebugSnapshot updated = {};
            if (movie.edit.stop == movie.sample.stop)
            {
                updated.stop = fvm_debug_stop_id(movie.tasks);
            }
            movie.edit.accepted = updated.stop && apply_value_edit(context, index, movie.edit);
            movie.edit.pending = false;
            if (movie.edit.accepted)
            {
                fvm_debug_watch_release(&index);
                std::memset(&index, 0, sizeof(index));
                if (!fvm_debug_capture_snapshot(&updated, context, point, &index))
                {
                    updated.length = 0;
                }
                updated.stopped = 1;
                movie.sample = updated;
            }
            fvm_port_sync_signal_all(movie.sync);
        }
        fvm_port_sync_wait(movie.sync);
    }
    const bool closing = movie.cancel;
    const MovieCommand command = movie.command;
    movie.sample.stopped = 0;
    fvm_port_sync_signal_all(movie.sync);
    movie.command = MovieIdle;
    fvm_port_sync_unlock(movie.sync);
    fvm_debug_watch_release(&index);
    return closing ? FVM_ERROR : resume(session, command);
}


/* EN: Render only between VM calls. Prepare the copy before taking the mailbox latch.
 * RU: Рисовать только между вызовами VM. Готовить копию до захвата очереди. */
bool publish(Session &session)
{
    PairedMovieGuest &guest = session.guest;
    MovieDebug &movie = session.movie;
    FVM_MovieClipPlaybackInfo playback;
    playback.struct_size = sizeof(playback);
    if (fvm_movieclip_get_playback_info(guest.context, guest.root, &playback) != FVM_OK ||
        session.scene.capture(guest) != FVM_OK)
    {
        return false;
    }
    fvm_detail::vector<unsigned char> next;
    fvm_detail::vector<char> scene_rows;
    changed_pixels(session, next);
    session.scene.encode(scene_rows);
    fvm_port_sync_lock(movie.sync);
    commit_scene(session, scene_rows, next);
    movie.frame = playback.frame;
    movie.ready = true;
    copy_trace(session);
    fvm_port_sync_unlock(movie.sync);
    return fvm_gc_background_step(guest.context, 0) == FVM_OK;
}


/* EN: Return pending input in FIFO order. Only the guest owns dispatch.
 * RU: Забрать события в порядке поступления. Вызывает обработчики только поток гостя. */
bool dispatch(Session &session, bool &handled)
{
    MovieDebug &movie = session.movie;
    MoviePointer events[FVM_DEBUG_MOVIE_INPUT_CAPACITY];
    fvm_port_sync_lock(movie.sync);
    if (!movie.cancel)
    {
        apply_point(session);
        apply_scene(session);
    }
    const bool cancelled = movie.cancel;
    const size_t count = movie.input_count;
    handled = count != 0;
    std::memcpy(events, movie.input, count * sizeof(*events));
    movie.input_count = 0;
    fvm_port_sync_unlock(movie.sync);
    if (cancelled)
    {
        return false;
    }
    bool imported = false;
    if (session.assets.cycle(imported) != FVM_OK)
    {
        return false;
    }
    handled = handled || imported;
    for (size_t i = 0; i < count; ++i)
    {
        if (!session.guest.pointer(events[i].phase, session.scene.stage_x(events[i].x, events[i].y),
                session.scene.stage_y(events[i].x, events[i].y)))
        {
            return false;
        }
    }
    return true;
}


/* EN: Run the initial stop and subsequent ticks, with wakeups for input and cancellation.
 * RU: Выполнить начальную остановку и такты, просыпаясь по вводу и отмене. */
void run(Session &session)
{
    MovieDebug &movie = session.movie;
    const fvm_detail::vector<unsigned char> &symbols = movie.symbols;
    double deadline;
    if (!session.guest.open(movie.swf, movie.mode, movie.font) || session.assets.bind() != FVM_OK)
    {
        return;
    }
    const int indexed = movie.abc_index;
    if (indexed < 0 || (!indexed && !symbols.empty() &&
            fvm_debug_load_swd(session.guest.context, movie.swf.begin(), movie.swf.size(),
                symbols.begin(), symbols.size()) != FVM_OK))
    {
        fvm_port_sync_lock(movie.sync);
        movie.failure = "Could not load matching ActionScript symbols";
        fvm_port_sync_unlock(movie.sync);
        return;
    }
    fvm_debug_tasks_set_sources(movie.tasks, session.guest.context);
    FVM_AsyncWorkerSetup workers = {};
    workers.mode = movie.mode;
    workers.install = fvm_paired_debug_worker;
    workers.state = movie.tasks;
    fvm_async_worker_setup(session.guest.context, &workers);
    session.enter_source = movie.start_at_source;
    if (!publish(session) ||
        fvm_debug_set_breakpoint_handler(session.guest.context, breakpoint, &session) != FVM_OK ||
        fvm_debug_step_action(session.guest.context) != FVM_OK || !fvm_port_monotonic_ms(&deadline))
    {
        return;
    }
    fvm_debug_set_checkpoint_probe(session.guest.context, checkpoint, &session);
    for (;;)
    {
        double now;
        bool handled;
        if (!dispatch(session, handled) || !fvm_port_monotonic_ms(&now))
        {
            return;
        }
        if (now >= deadline)
        {
            if (session.guest.advance() != FVM_OK || !fvm_port_monotonic_ms(&now))
            {
                return;
            }
            deadline = now + movie.period;
            handled = true;
        }
        if (handled && !publish(session))
        {
            return;
        }
        fvm_port_sync_lock(movie.sync);
        const bool wait = movie.cancel || movie.input_count || movie.point.pending || movie.scene_input.pending || movie.assets.answered ||
            fvm_port_sync_wait_ms(movie.sync, static_cast<unsigned long>(deadline - now + 1)) != 0;
        fvm_port_sync_unlock(movie.sync);
        if (!wait)
        {
            return;
        }
    }
}
}


/* EN/RU: See player_preview_debug_state.hpp. / См. player_preview_debug_state.hpp. */
void fvm_paired_run_debug_movie(void *borrowed)
{
    MovieDebug &movie = *static_cast<MovieDebug *>(borrowed);
    Session session(movie);
    try
    {
        run(session);
    }
    catch (const std::bad_alloc &)
    {
    }
    fvm_port_sync_lock(movie.sync);
    copy_trace(session);
    movie.failed = !movie.cancel;
    fvm_port_sync_unlock(movie.sync);
}
