/* Copyright (c) 2026 bhgv
 * EN: Drive the debug movie on its own VM thread and suspend at rooted AVM1 actions.
 * RU: Исполнять отлаживаемый ролик в его потоке и останавливать на действиях AVM1 с корнями.
 */
#include "player_preview_debug_state.hpp"
#include "preview_clock.hpp"
#include "preview_motion_clock.hpp"
#include "flashvm/swf.h"
#include "../../../ports/monotonic_port.h"
#include "../../gc/background/background.h"
#include "../../jit/mode_internal.hpp"
#include "../source_debug_view.h"
#include "../crash_internal.hpp"
#include "../debug_watch_mailbox.hpp"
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
    fvm_detail::vector<unsigned char> target;      /* Exact frame pending presentation. */
    FVM_PreviewMotionClock motion;                  /* Display-only timer on this thread. */
    bool enter_source;                             /* Find a mapped line after startup or return. */

    /* EN/RU: Borrow the mailbox. / Заимствовать почтовый ящик. */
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


/* EN: Finish a pending transition without touching the guest heap. Return
 * whether a new image can be published from the guest's pixel buffer.
 * RU: Завершить переход без обращения к куче гостя. Вернуть, появился ли
 * новый кадр в буфере гостя для публикации. */
bool settle_motion(Session &session)
{
    if (!session.motion.active())
    {
        return false;
    }
    session.motion.clear();
    session.guest.pixels.swap(session.target);
    return true;
}


/* EN: Render a due paint sample, or deliver the exact frame at the deadline.
 * RU: Нарисовать очередной промежуточный отсчёт или показать точный кадр в срок. */
void present_motion(Session &session, double now)
{
    const double fraction = session.motion.fraction(now);
    if (fraction >= 1 || session.guest.sample(fraction) != FVM_OK)
    {
        session.motion.clear();
        session.guest.pixels.swap(session.target);
    }
    fvm_detail::vector<unsigned char> next;
    changed_pixels(session, next);
    if (!next.empty())
    {
        fvm_port_sync_lock(session.movie.sync);
        session.movie.pixels.swap(next);
        fvm_paired_debug_notice(session.movie);
        fvm_port_sync_unlock(session.movie.sync);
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
        if (settle_motion(session))
        {
            changed_pixels(session, pixels);
        }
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
    else if (!pixels.empty())
    {
        movie.pixels.swap(pixels);
    }
    movie.scene_input.pending = false;
    ++movie.scene_ack;
    fvm_paired_debug_notice(movie);
}


/* EN: Dequeue with the latch held. Scan the guest's source and change its point
 * outside the latch, then reacquire it to acknowledge the same pending command.
 * RU: Забрать команду под замком. Поиск исходника и установка точки выполняются
 * вне замка, затем под ним подтверждается та же команда. */
void apply_point(Session &session)
{
    MovieDebug &movie = session.movie;
    MoviePoint point = movie.point;
    if (point.pending)
    {
        fvm_port_sync_unlock(movie.sync);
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
        fvm_port_sync_lock(movie.sync);
        movie.point.status = point.status;
        movie.point.pending = false;
        ++movie.point.ack;
        fvm_paired_debug_notice(movie);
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
    if (!movie.cancel)
    {
        apply_point(session);
    }
    const bool closing = movie.cancel;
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


#include "player_preview_debug_run_stop.inc"


/* EN: Render only between VM calls. Prepare the copy before taking the mailbox latch.
 * RU: Рисовать только между вызовами VM. Готовить копию до захвата очереди. */
bool publish(Session &session, double deadline = 0)
{
    PairedMovieGuest &guest = session.guest;
    MovieDebug &movie = session.movie;
    FVM_MovieClipPlaybackInfo playback;
    playback.struct_size = sizeof(playback);
    if (fvm_movieclip_get_playback_info(guest.context, guest.root, &playback) != FVM_OK ||
        session.scene.capture(guest, false, deadline > 0) != FVM_OK)
    {
        return false;
    }
    fvm_detail::vector<unsigned char> next;
    fvm_detail::vector<char> scene_rows;
    double now;
    if (guest.moving && deadline > 0 && fvm_port_monotonic_ms(&now) && session.motion.begin(now, deadline))
    {
        session.target.swap(guest.pixels);
    }
    else
    {
        session.motion.clear();
        changed_pixels(session, next);
    }
    session.scene.encode(scene_rows);
    fvm_port_sync_lock(movie.sync);
    commit_scene(session, scene_rows, next);
    movie.frame = playback.frame;
    movie.ready = true;
    copy_trace(session);
    fvm_paired_debug_notice(movie);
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
    if (!session.guest.open(movie.swf, movie.mode, movie.font) || session.assets.bind() != FVM_OK)
    {
        return;
    }
    session.guest.enable_layers();
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    if (fvm_swf_info(session.guest.context, &info) != FVM_OK)
    {
        return;
    }
    const double authored = info.frame_rate_fixed8 ? info.frame_rate_fixed8 / 256.0 : 12.0;
    const double rate = movie.requested_rate ? movie.requested_rate : authored;
    fvm_port_sync_lock(movie.sync);
    movie.rate = rate;
    fvm_port_sync_unlock(movie.sync);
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
    double now;
    if (!publish(session) ||
        fvm_debug_set_breakpoint_handler(session.guest.context, breakpoint, &session) != FVM_OK ||
        fvm_debug_step_action(session.guest.context) != FVM_OK || !fvm_port_monotonic_ms(&now))
    {
        return;
    }
    FVM_PreviewClock clock(now, rate);
    fvm_debug_set_checkpoint_probe(session.guest.context, checkpoint, &session);
    for (;;)
    {
        bool handled;
        if (!fvm_port_monotonic_ms(&now))
        {
            return;
        }
        if (session.motion.active() && now >= session.motion.wake(clock.deadline()))
        {
            present_motion(session, now);
        }
        if (!dispatch(session, handled) || !fvm_port_monotonic_ms(&now))
        {
            return;
        }
        double target_deadline = 0;
        if (clock.due(now))
        {
            clock.advance(now);
            if (session.guest.advance() != FVM_OK)
            {
                return;
            }
            handled = true;
            target_deadline = clock.deadline();
        }
        if ((handled && !publish(session, target_deadline)) || !fvm_port_monotonic_ms(&now))
        {
            return;
        }
        const double wake = session.motion.wake(clock.deadline());
        fvm_port_sync_lock(movie.sync);
        const bool wait = movie.cancel || movie.input_count || movie.point.pending || movie.scene_input.pending ||
            movie.assets.answered || now >= wake ||
            fvm_port_sync_wait_ms(movie.sync, static_cast<unsigned long>(wake - now) + 1);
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
    {
        Session session(movie);
        try
        {
            run(session);
        }
        catch (const std::bad_alloc &)
        {
        }
        fvm_debug_tasks_cancel(movie.tasks);
        fvm_port_sync_lock(movie.sync);
        copy_trace(session);
        movie.failed = !movie.cancel;
        fvm_paired_debug_notice(movie);
        fvm_port_sync_unlock(movie.sync);
    }
    fvm_paired_relinquish_debug(movie);
}
