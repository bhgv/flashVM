/* Copyright (c) 2026 bhgv
 * EN: Present paired SWFs with the stock desktop input and raster paths.
 * RU: Отрисовка парного SWF штатным растером и обработкой событий рабочего стола.
 */
#define _POSIX_C_SOURCE 200809L /* mkstemp, fdopen and reliable output path replacement. */
#include "player_view.h"
#include "flashvm/movie_preview.h"
#include "player_catalog.h"
#include "player_asset_text.h"
#include "player_native_source.h"
#include "player_help_history.h"
#include "player_crash_reports.h"
#include "movie_load.h"
#include "player_terminal.h"
#include "playback_clock.h"
#include "flashvm/movieclip.h"
#include "flashvm/stage.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "flashvm/function.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc_roots.h"
#include "../../ports/monotonic_port.h"
#ifdef FVM_STYXRPC_WINDOW
#include "window.h"
#ifdef FVM_STYXRPC_ASYNC_RASTER
#include "../avm2/pointer_bounds.h"
#include "../render/movie_raster.h"
#include "../render/render_queue_internal.h"

#include "player_view_damage.h"
#endif
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define PAIRED_RGBA_BYTES 4U         /* Pixel width of FlashVM raster buffers. */
#define PAIRED_RGB_BYTES 3U          /* Pixel width of binary PPM output. */
#define PAIRED_MAX_PIXELS 4096U      /* Limit per dimension of the existing raster backend. */
#ifdef FVM_STYXRPC_WINDOW
#include <SDL.h>

#define PAIRED_CLIPBOARD_WRITES 64U /* Outstanding async editor copy permissions. */
#include <pthread.h>

/* EN: Translate transport and worker notifications into SDL wake events.
 * RU: Передать сигналы транспорта и рабочих потоков в очередь событий SDL. */
typedef struct ViewWake
{
    PhyBidir *mux;              /* Borrowed until the observer joins. */
    RemotePhy *lane;           /* Borrowed interrupt for retiring the observer. */
    unsigned lane_id;          /* Immutable mux channel index while running. */
    Uint32 event;              /* SDL event type installed by the window owner. */
    pthread_t thread;          /* Joined before releasing the mux or closing the window. */
    int running;               /* Window owner's join obligation. */
    int queued;                /* Atomic latch for one outstanding SDL event. */
    int stop;                  /* Atomic request to retire the observer. */
} ViewWake;
#endif

struct FVM_PairedView
{
    FVM_RasterSurface surface; /* Owned reusable raster storage. */
    const char *capture;       /* Borrowed PPM path, NULL without capture. */
#ifdef FVM_STYXRPC_WINDOW
    FVM_DesktopWindow *window; /* Owned on the same thread as the VM. */
    ViewWake wake;            /* Native waiter for the server lane and worker completions. */
    int windowed;             /* Open a window after the first movie arrives. */
    int remote_input;         /* Exclusive DisVM grant; no native guest events. */
    int trace_frames;         /* Opt-in capture-to-present timestamps on the SDL owner. */
    int painted;              /* The current canvas has an initial frame. */
    unsigned long seen_input; /* Native input serial applied to this movie. */
    unsigned long input_serial; /* Identity assigned to each newly installed input object. */
    unsigned long input_owner;  /* Identity whose queued events belong to the visible movie. */
    unsigned long activity;     /* Changes when the AS handler can take new input. */
    double mouse_x;             /* Last delivered mouse point in stage pixels. */
    double mouse_y;             /* Last delivered mouse point in stage pixels. */
    unsigned mouse_button;     /* Held button at that point, or zero. */
    FVM_DesktopHostEvent wheel_event; /* Current admitted wheel, consumed by the desktop camera only. */
    int reference_gesture;    /* One clipboard or reference action per admitted primary press. */
    int clipboard_gesture;    /* Clipboard operations permitted by the admitted input. */
    unsigned clipboard_serial; /* Last copy permission issued on this view. */
    unsigned clipboard_writes[PAIRED_CLIPBOARD_WRITES]; /* Unused copy permissions by serial. */
    FVM_HelpHistory help_history; /* Owner-local persisted documentation history. */
#ifdef FVM_STYXRPC_ASYNC_RASTER
    unsigned long gesture_activity; /* Input serial already offered ahead of other work. */
    void (*notify)(void *);    /* Wake a host waiting on the transport. */
    void *notify_state;        /* Borrowed until the session detaches. */
    FVM_RenderQueue *raster_queue; /* Latest scene or dependent patch; two workers for detached scenes. */
    FVM_RenderQueue *drag_queue; /* Independent worker for compositing the displayed scene. */
    unsigned char *patch_pixels; /* One spare output buffer for pane and drag jobs. */
    size_t patch_bytes;          /* Exact byte capacity of the spare buffer. */
    FVM_RasterSurface retained_pixels; /* Last complete raster, moved to the next job. */
    int raster_pending; /* The latest scene, camera or pane job has yet to be collected. */
    unsigned long detached_scene; /* Pending replacement-safe scene ticket, or zero for dependent work. */
    unsigned long detached_inputs; /* Native input count recorded with that detached scene. */
    int drag_pending;   /* One preview job borrows the displayed recording or layers. */
    PairedDamage damage[PAIRED_DAMAGE_LIMIT]; /* Pending pane invalidations in publication order. */
    unsigned damage_count;                  /* Occupied entries in the owner FIFO. */
    unsigned retained_keys[PAIRED_DAMAGE_LIMIT]; /* Clean pane roots certified by the active owner. */
    unsigned retained_count;                /* Number of known-clean keys in the scoped revision. */
    unsigned long retained_revision;        /* Exact revision for which the certificate is valid. */
    unsigned long retained_input;           /* Native input count sampled when publishing that certificate. */
    unsigned long presented_inputs;         /* Native input count recorded with the displayed frame. */
    PairedInk ink;                          /* Native incremental stroke scoped to this view. */
    FVM_RenderQueue *shelf_queue; /* Detached fixed card work, independent of editor raster jobs. */
    int tab_presented;          /* Yield to new input after presenting the priority editor. */
    int editor_recover_scene;      /* An editor patch superseded detached work for the rest of the scene. */
    unsigned long stage_revision; /* EN/RU: AVM2 sequence / счётчик AVM2. */
    int stage_bound;               /* EN/RU: Stage opts in / сцена подключена. */
    int stage_motion;              /* EN/RU: Camera input / ввод камеры. */
    int stage_rebound;             /* EN/RU: A replacement hit tree / заменённое дерево ввода. */
    int stage_movie_preview;       /* EN/RU: Test Movie is running / открыт тестовый ролик. */
    unsigned long camera_revision; /* Latest frame published with only a camera translation. */
    unsigned long camera_from;     /* Frame at the start of this sequence of translations. */
    unsigned long camera_cache_from; /* Camera sequence owning the returned native planes. */
    double camera_x;                /* Latest requested table origin in stage pixels. */
    double camera_y;                /* Latest requested table origin in stage pixels. */
    int camera_settling;            /* Latest request adopts the painted geometry on the owner. */
    int camera_failed;              /* Use ordinary frames until a new camera sequence. */
    int camera_repaint;             /* Deferred content or geometry publication during translation. */
    FVM_MovieCamera *camera;        /* Returned planes, exclusively owned by an outstanding job during paint. */
    const FVM_MovieRaster *camera_base; /* Borrowed by the returned planes. */
    FVM_MovieRaster *camera_source; /* Optional owned replacement for the displayed recording. */
    unsigned long displayed_scene; /* Hit geometry revision actually presented to the window. */
    FVM_MovieRaster *displayed_recording; /* Detached painter tree for the displayed scene. */
    FVM_MovieDrag *drag_layers; /* Frozen native planes, retained until pending jobs return. */
    unsigned long drag_layers_epoch; /* Capture that owns the retained planes. */
    unsigned drag_reuse_key;    /* Last dropped pane with a still valid frozen background. */
    unsigned drag_key;          /* Captured pane ID, zero when idle. */
    unsigned long drag_epoch;   /* Discards stale drag completions. */
    double drag_deadline;      /* Next optional motion raster deadline, in monotonic milliseconds. */
    int drag_origin_x;          /* Press pixel in the displayed scene. */
    int drag_origin_y;          /* Press pixel in the displayed scene. */
    int drag_dx;                /* Latest pointer displacement in output pixels. */
    int drag_dy;                /* Latest pointer displacement in output pixels. */
    int drag_travel;            /* Largest coordinate displacement in this capture. */
    int drag_painted_x;         /* Last displayed horizontal displacement. */
    int drag_painted_y;         /* Last displayed vertical displacement. */
    int drag_shown;             /* At least one composite of these layers was displayed. */
    int drag_released;          /* Keep the preview until AS publishes the local drop. */
    unsigned long drag_drop_revision; /* Final geometry revision eligible for a tile-only commit. */
    double drag_drop_x;         /* Exact snapped screen displacement before pixel rounding. */
    double drag_drop_y;         /* Exact snapped screen displacement before pixel rounding. */
    int drag_resize;            /* Apply size deltas to the retained pane. */
    int drag_hidden;            /* Latest local visibility after a drop. */
    int drag_painted_resize; /* Whether the previous footprint used the resize interpretation. */
    int drag_painted_hidden;    /* Visibility of the last presented composite. */
    int drag_shelf_width;       /* Right edge of the drop zone in stage pixels. */
    int drag_shelf_top;         /* Top edge of the drop zone in stage pixels. */
    int drag_touch;             /* Two-contact group instead of a primary mouse drag. */
    FVM_DesktopHostEvent drag_event; /* FIFO head reserved for capture or ordinary delivery. */
    int drag_event_pending;     /* The reserved head precedes further native dequeues. */
    int drag_event_result;      /* Positive drop key or negative ordinary event. */
    int input_offered;          /* The last take offered an unconsumed pointer event. */
    unsigned last_input_kind;   /* Copied input variant for capture admission. */
#endif
    unsigned long painted_revision; /* Most recent explicitly published raster, or zero initially. */
#endif
};

#include "player_view_input.inc"

/* EN/RU: See player_view.h. / См. player_view.h. */
FVM_PairedView *fvm_paired_view_create(int windowed, const char *capture)
{
    FVM_PairedView *view;
#ifndef FVM_STYXRPC_RASTER
    if (windowed || capture)
    {
        fputs("flashvm_styx_player: presentation requires GRAPHICS_AGG or GRAPHICS_CAIRO\n", stderr);
        return NULL;
    }
#endif
#ifndef FVM_STYXRPC_WINDOW
    if (windowed)
    {
        fputs("flashvm_styx_player: --window requires the SDL2 desktop frontend\n", stderr);
        return NULL;
    }
#endif
    view = calloc(1, sizeof(*view));
    if (view)
    {
#ifdef FVM_STYXRPC_WINDOW
        const char *trace = getenv("FVM_PAIRED_FRAME_TIMING");
        view->trace_frames = trace && strcmp(trace, "1") == 0;
        view->windowed = windowed;
#endif
        view->capture = capture;
    }
    return view;
}


#include "player_view_surface.inc"
#include "player_view_wake.inc"

#ifdef FVM_STYXRPC_WINDOW

/* EN: Mark capture on the window thread only when profiling this view. Zero disables the sample.
 * RU: Засечь начало записи в потоке окна только при профилировании. Ноль отключает замер. */
static double paired_frame_start(const FVM_PairedView *view)
{
    double start = 0;
    if (view->trace_frames)
    {
        (void)fvm_port_monotonic_ms(&start);
    }
    return start;
}


/* EN: Log milliseconds only for a successful present on the owner. Discarded jobs never count.
 * RU: Вывести миллисекунды только после успешного показа владельцем. Отброшенные задания не учитываются. */
static void paired_frame_finish(double start)
{
    double end;
    if (start > 0 && fvm_port_monotonic_ms(&end) && end >= start)
    {
        fprintf(stderr, "FVM_PAIRED_FRAME %.3f %.3f\n", start, end - start);
    }
}


#ifdef FVM_STYXRPC_ASYNC_RASTER
#include "player_view_raster.inc"

#endif
/* EN: Use the native input already admitted on the SDL owner and match the canvas.
 * RU: Применить принятый у SDL-владельца ввод и согласовать размеры холста. */
static int update_window(FVM_PairedView *view, FVM_Context *context, FVM_Object *root, FVM_Affine *viewport)
{
    unsigned int previous_width = view->surface.width;
    unsigned int previous_height = view->surface.height;
    unsigned int bounds[4] = {0, 0, 0, 0};
    unsigned long input;
    FVM_Value input_object, desktop;
    const char *title = fvm_get_global(context, "hostInput", &input_object) == FVM_OK &&
        input_object.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, input_object.object, "desktopIdeWindow", &desktop) == FVM_OK &&
        desktop.type == FVM_VALUE_BOOLEAN && desktop.boolean ? "Dis IDE" : "FlashVM Styx";
    int follow = resize_policy(context, bounds) != NULL;
    int direct;
    if (!stage_surface(view, context, viewport))
    {
        return -1;
    }
    if (previous_width != view->surface.width || previous_height != view->surface.height)
    {
#ifdef FVM_STYXRPC_ASYNC_RASTER
        reset_ink(view);
#endif
        view->painted_revision = 0;
        view->painted = 0;
        if (view->window && !follow)
        {
            stop_wake(&view->wake);
            fvm_desktop_window_close(view->window);
            view->window = NULL;
        }
    }
    if (!view->window)
    {
        ViewWake *wake = &view->wake;
        view->window = fvm_desktop_window_open(title, view->surface.width, view->surface.height);
        if (!view->window)
        {
            return -1;
        }
        fvm_desktop_window_block_guest_input(view->window, view->remote_input);
        wake->event = SDL_RegisterEvents(1);
        if (!wake->mux || wake->event == (Uint32)-1 || pthread_create(&wake->thread, NULL, forward_wake, wake))
        {
            return -1;
        }
        wake->running = 1;
    }
    fvm_desktop_window_set_title(view->window, title);
    direct = update_input_owner(view, context);
    if (direct < 0 || !fvm_desktop_window_follow_size(view->window, follow ? bounds[0] : 0, follow ? bounds[1] : 0,
            follow ? bounds[2] : 0, follow ? bounds[3] : 0) ||
        (follow && !fvm_desktop_window_canvas(view->window, view->surface.width, view->surface.height)))
    {
        fprintf(stderr, "flashvm_styx_player: window extent update: %s\n", fvm_desktop_window_error());
        return -1;
    }
    input = fvm_desktop_window_input_serial(view->window);
    if (view->seen_input != input
#ifdef FVM_STYXRPC_ASYNC_RASTER
        && !view->drag_key
#endif
    )
    {
        ++view->activity;
    }
    view->seen_input = input;
    if (fvm_desktop_window_status(view->window) != FVM_OK ||
        fvm_desktop_window_sync_stage(view->window, context) != FVM_OK ||
        (!view->remote_input && !direct && fvm_desktop_window_pump_clip_input(view->window, context, root, -viewport->x0, -viewport->y0) != FVM_OK))
    {
        return -1;
    }
    return 1;
}
#endif


/* EN/RU: See player_view.h. / См. player_view.h. */
void fvm_paired_view_remote_input(FVM_PairedView *view, int enabled)
{
#ifdef FVM_STYXRPC_WINDOW
    if (view)
    {
        view->remote_input = enabled != 0;
        if (view->window)
        {
            fvm_desktop_window_block_guest_input(view->window, view->remote_input);
        }
    }
#else
    (void)view;
    (void)enabled;
#endif
}


/* EN/RU: See player_view.h. / См. player_view.h. */
unsigned long fvm_paired_view_activity(const FVM_PairedView *view)
{
#ifdef FVM_STYXRPC_WINDOW
    return view ? view->activity : 0;
#else
    (void)view;
    return 0;
#endif
}


/* EN/RU: See player_view.h. / См. player_view.h. */
void fvm_paired_view_invalidate(FVM_PairedView *view)
{
#ifdef FVM_STYXRPC_WINDOW
    if (view)
    {
        view->painted = 0;
    }
#else
    (void)view;
#endif
}


/* EN/RU: See player_view.h. / См. player_view.h. */
int fvm_paired_view_step(FVM_PairedView *view, FVM_StyxRpcPlayback *playback,
    FVM_PlaybackDispatch dispatch, void *state, int advanced, int *wait_ms)
{
#ifdef FVM_STYXRPC_WINDOW
    FVM_Context *context;
    FVM_Object *root;
    if (view && view->windowed && fvm_styxrpc_playback_scene(playback, &context, &root))
    {
        FVM_Affine viewport;
        unsigned long revision;
        unsigned int bounds[4];
        unsigned long before_input = view->seen_input;
        if (update_window(view, context, root, &viewport) < 0)
        {
            return -1;
        }
#ifdef FVM_STYXRPC_ASYNC_RASTER
        if (!view->stage_bound && view->drag_key && view->displayed_scene == input_revision(context, "sceneRevision"))
        {
            advance_drag_input(view);
        }
        if (view->gesture_activity != view->activity)
        {
            view->gesture_activity = view->activity;
            if (!view->stage_bound && view->displayed_scene && offer_pointer_input(view) &&
                fvm_styxrpc_playback_dispatch(playback, dispatch_gesture, NULL) != FVM_OK)
            {
                return -1;
            }
        }
        if (!view->stage_bound && view->drag_key)
        {
            advance_drag_input(view);
            revision = input_revision(context, "frameRevision");
            if (!present_async(view, context, root, revision, wait_ms))
            {
                return -1;
            }
            if (view->drag_pending && !view->drag_shown && !view->drag_released)
            {
                return 1;
            }
        }
        if (!present_input_damage(view, context, wait_ms))
        {
            return -1;
        }
        /* EN: A pane can finish here or in present_async. Preserve this turn's
         * new input and movie advancement when they still need publication.
         * RU: Панель может завершиться здесь или в present_async. Сохранить
         * публикацию новых событий и продвижения фильма текущего прохода. */
        if (!advanced && before_input == view->seen_input && yield_after_tab(view, wait_ms))
        {
            return 1;
        }
#endif
        if (fvm_styxrpc_playback_dispatch(playback, dispatch, state) != FVM_OK)
        {
            return -1;
        }
        if (fvm_desktop_window_sync_stage(view->window, context) != FVM_OK)
        {
            return -1;
        }
#ifdef FVM_STYXRPC_ASYNC_RASTER
        if (!stage_publication(view, context, advanced || before_input != view->seen_input))
        {
            return -1;
        }
#endif
        revision = input_revision(context, "frameRevision");
#ifdef FVM_STYXRPC_ASYNC_RASTER
        if (revision)
        {
            if (!present_async(view, context, root, revision, wait_ms))
            {
                return -1;
            }
        }
        else
#endif
        if ((!revision && (!view->painted || advanced || before_input != view->seen_input)) ||
            (revision && revision != view->painted_revision))
        {
            double start = paired_frame_start(view);
            if (fvm_stage_prepare_render(context) != FVM_OK || !stage_surface(view, context, &viewport) ||
                (resize_policy(context, bounds) && !fvm_desktop_window_canvas(view->window,
                    view->surface.width, view->surface.height)) ||
                !render(&view->surface, context, root, &viewport) ||
                !fvm_desktop_window_present(view->window, &view->surface, view->surface.stride * view->surface.height))
            {
                return -1;
            }
            paired_frame_finish(start);
            view->painted = 1;
            if (view->painted_revision != revision)
            {
                ++view->activity;
                view->painted_revision = revision;
                *wait_ms = 0;
            }
        }
        return fvm_desktop_window_sync_cursor(view->window, context) == FVM_OK ? 1 : -1;
    }
#else
    (void)view;
    (void)advanced;
    (void)wait_ms;
#endif
    return fvm_styxrpc_playback_dispatch(playback, dispatch, state) == FVM_OK ? 1 : -1;
}

#include "player_view_capture.inc"

/* EN/RU: See player_view.h. / См. player_view.h. */
void fvm_paired_view_notify(FVM_PairedView *view, void (*notify)(void *), void *state)
{
#if defined(FVM_STYXRPC_WINDOW) && defined(FVM_STYXRPC_ASYNC_RASTER)
    if (view)
    {
        fvm_render_queue_notify(view->raster_queue, notify, state);
        fvm_render_queue_notify(view->drag_queue, notify, state);
        view->notify = notify;
        view->notify_state = state;
    }
#else
    (void)view;
    (void)notify;
    (void)state;
#endif
}


/* EN/RU: See player_view.h. / См. player_view.h. */
void fvm_paired_view_destroy(FVM_PairedView *view)
{
    if (view)
    {
#ifdef FVM_STYXRPC_WINDOW
        stop_wake(&view->wake);
        fvm_help_history_close(&view->help_history);
#ifdef FVM_STYXRPC_ASYNC_RASTER
        fvm_render_queue_destroy(view->shelf_queue);
        fvm_render_queue_destroy(view->drag_queue);
        fvm_render_queue_destroy(view->raster_queue);
        free(view->patch_pixels);
        free(view->retained_pixels.pixels);
        fvm_movie_camera_destroy(view->camera);
        fvm_movie_raster_destroy(view->camera_source);
        fvm_movie_drag_destroy(view->drag_layers);
        fvm_movie_raster_ink_destroy(view->ink.raster);
        fvm_movie_raster_destroy(view->displayed_recording);
#endif
        fvm_desktop_window_close(view->window);
#endif
        free(view->surface.pixels);
        free(view);
    }
}
