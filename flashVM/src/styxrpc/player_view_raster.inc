/* Copyright (c) 2026 bhgv
 * EN: Present raster jobs on the SDL owner while FlashVM continues dispatching.
 * RU: Показывать результаты растера у владельца SDL, пока FlashVM обрабатывает события.
 */
#define PAIRED_DRAG_PREVIEW_MS 8.0 /* Native motion coalescing interval, independent of the SWF clock. */


/* EN: Return current-thread CPU milliseconds for optional pane timing, or -1
 * when unavailable. / RU: Вернуть процессорное время текущего потока для
 * замера панели в миллисекундах или -1, если часы недоступны. */
static double paired_thread_cpu(void)
{
#ifdef CLOCK_THREAD_CPUTIME_ID
    struct timespec value;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &value) == 0)
    {
        return (double)value.tv_sec * 1000.0 + (double)value.tv_nsec / 1000000.0;
    }
#endif
    return -1;
}

typedef struct PairedRasterFrame
{
    double capture_ms;                  /* Monotonic capture start, zero if timing is disabled. */
    double walk_ms;                     /* Elapsed owner-side display traversal and recording. */
    double walk_cpu;                    /* Owner CPU for the pane capture, or negative if unavailable. */
    double pane_started;                /* Worker start after receiving a detached patch. */
    double pane_finished;               /* Worker completion before notifying the owner. */
    double pane_cpu;                    /* Worker CPU for the pane patch, or negative if unavailable. */
    FVM_DesktopRasterStats raster_stats; /* Worker-side raster and composition timings. */
    FVM_MovieRaster *recording;
    FVM_RasterSurface surface;
    unsigned long owner, revision, scene;
    unsigned long presented_inputs;     /* Input count sampled with the owner's capture. */
    int scoped;                         /* Capture used a revision-specific clean-pane certificate. */
    unsigned pane_slot;                 /* One plus the rooted damage slot, or zero for a full frame. */
    unsigned long pane_serial;          /* Exact invalidation admitted to the worker. */
    int pane_edges[4];                   /* Visible intersection of the pane's tile. */
    int pane_coverage[4];                /* The same intersection relative to the tile. */
    int pane_complete;                   /* This patch refreshes all queued damage to that revision. */
    unsigned drag_key;                  /* Zero for a full scene capture. */
    unsigned long drag_epoch;           /* Native capture generation copied on submission. */
    int dx;                             /* Shift of the pane bitmap in stage pixels. */
    int dy;                             /* Shift of the pane bitmap in stage pixels. */
    int resize;                         /* Scale the retained pane around its origin. */
    int hidden;                         /* Compose only background and front layers. */
    FVM_DesktopDragPose previous_drag;   /* Preview actually shown before this submission. */
    int drag_damage[4];                  /* Device rectangle owned by this preview result. */
    const FVM_MovieRaster *drag_source;  /* Borrowed retained paint tree for preparation. */
    const FVM_MovieDrag *drag_layers;    /* Borrowed immutable planes after preparation. */
    FVM_MovieDrag *prepared;             /* Owned result of a first drag job. */
    unsigned long camera_from;          /* Nonzero base revision for a translated camera frame. */
    const FVM_MovieRaster *camera_base;   /* Detached source borrowed for this gesture. */
    FVM_MovieRaster *camera_source;      /* Owned source if the displayed recording was incompatible. */
    FVM_MovieCamera *camera;             /* Worker owns the two mutable table planes until completion. */
    int settling;                       /* Worker produces an adopted desktop after drawing the camera. */
    FVM_MovieRaster *settled;            /* Owned placement snapshot for the owner. */
    int camera_damage[4];               /* Half-open patch, or first entry -1 for a complete camera frame. */
    double camera_x;                     /* Absolute device origin of the table. */
    double camera_y;                     /* Absolute device origin of the table. */
} PairedRasterFrame;

/* EN: Drop an independent frame on either thread. / RU: Освободить независимый кадр в любом потоке. */
static void release_raster(void *job)
{
    PairedRasterFrame *frame = job;
    fvm_movie_raster_destroy(frame->recording);
    fvm_movie_raster_destroy(frame->settled);
    fvm_movie_camera_destroy(frame->camera);
    fvm_movie_raster_destroy(frame->camera_source);
    fvm_movie_drag_destroy(frame->prepared);
    free(frame->surface.pixels);
    free(frame);
}

/* EN: Paint on the worker. / RU: Растеризовать в рабочем потоке. */
static FVM_Result execute_raster(void *job)
{
    PairedRasterFrame *frame = job;
    if (frame->camera_from)
    {
        FVM_Result result = fvm_movie_camera_draw(&frame->camera, frame->camera_base, frame->recording,
            frame->camera_x, frame->camera_y, &frame->surface, frame->camera_damage);
        if (result == FVM_OK && frame->settling)
        {
            frame->settled = fvm_movie_camera_settle(frame->camera, frame->recording, frame->camera_x, frame->camera_y);
        }
        return result;
    }
    if (frame->drag_key)
    {
        FVM_DesktopDragPose next;
        if (!frame->drag_layers)
        {
            FVM_Result result = fvm_movie_drag_prepare(frame->drag_source, frame->drag_key, &frame->prepared);
            if (result != FVM_OK)
            {
                return result;
            }
            frame->drag_layers = frame->prepared;
        }
        next.dx = frame->dx;
        next.dy = frame->dy;
        next.hidden = frame->hidden;
        next.resize = frame->resize;
        return fvm_movie_drag_draw_damage(frame->drag_layers, &frame->previous_drag, &next,
            &frame->surface, frame->drag_damage);
    }
    if (frame->pane_slot)
    {
        FVM_Result result;
        double worker_cpu = -1;
        if (frame->capture_ms > 0)
        {
            (void)fvm_port_monotonic_ms(&frame->pane_started);
            worker_cpu = paired_thread_cpu();
        }
        result = fvm_movie_raster_patch_desktop_rect(frame->recording, &frame->surface, frame->pane_edges);
        if (frame->pane_started > 0)
        {
            double finished_cpu = paired_thread_cpu();
            frame->pane_cpu = finished_cpu >= worker_cpu && worker_cpu >= 0 ? finished_cpu - worker_cpu : -1;
            (void)fvm_port_monotonic_ms(&frame->pane_finished);
        }
        return result;
    }
    return fvm_movie_raster_draw_desktop_profiled(frame->recording, &frame->surface,
        frame->capture_ms > 0 ? &frame->raster_stats : NULL);
}

/* EN: Transfer the current scene to the raster worker, with no live heap edges.
 * RU: Передать текущий снимок рабочему потоку без ссылок на живую кучу. */
static int submit_raster(FVM_PairedView *view, FVM_Context *context, FVM_Object *root,
    unsigned long revision, unsigned long scene)
{
    FVM_Affine viewport;
    FVM_RasterColor background = {255, 255, 255, 255};
    double start = paired_frame_start(view);
    FVM_ExecutionStats before = {0}, after = {0};
    FVM_DesktopCapture capture = {0};
    int scoped = revision && revision == view->retained_revision && view->displayed_recording &&
        view->seen_input == view->retained_input;
    FVM_Result result;
    PairedRasterFrame *frame;
    before.struct_size = after.struct_size = sizeof(before);
    if (scoped && fvm_execution_get_stats(context, &before) != FVM_OK)
    {
        scoped = 0;
    }
    result = fvm_stage_prepare_render(context);
    if (result != FVM_OK)
    {
        return 0;
    }
    result = fvm_stage_get_background(context, &background);
    if ((result != FVM_OK && result != FVM_NOT_FOUND) || !stage_surface(view, context, &viewport))
    {
        return 0;
    }
    frame = calloc(1, sizeof(*frame));
    if (!frame)
    {
        return 0;
    }
    if (scoped && fvm_execution_get_stats(context, &after) == FVM_OK &&
        before.interpreter_entries == after.interpreter_entries && before.native_entries == after.native_entries)
    {
        capture.base = view->displayed_recording;
        capture.clean_keys = view->retained_keys;
        capture.clean_count = view->retained_count;
    }
    frame->capture_ms = start;
    frame->owner = view->input_serial;
    frame->presented_inputs = view->seen_input;
    frame->scoped = capture.base != NULL;
    frame->revision = revision;
    frame->scene = scene;
    frame->surface = view->surface;
    frame->surface.pixels = NULL;
    if (view->retained_pixels.pixels && view->retained_pixels.width == frame->surface.width &&
        view->retained_pixels.height == frame->surface.height &&
        view->retained_pixels.stride == frame->surface.stride)
    {
        frame->surface.pixels = view->retained_pixels.pixels;
        view->retained_pixels.pixels = NULL;
    }
    else
    {
        frame->surface.pixels = malloc(frame->surface.stride * frame->surface.height);
    }
    {
        const double walk = paired_frame_start(view);
        double done;
        if (!frame->surface.pixels || fvm_movie_raster_capture_desktop(context, root, &viewport,
            frame->surface.width, frame->surface.height, background, &capture, &frame->recording) != FVM_OK)
        {
            release_raster(frame);
            return 0;
        }
        if (walk > 0 && fvm_port_monotonic_ms(&done))
        {
            frame->walk_ms = done - walk;
        }
    }
    if (fvm_render_queue_submit(view->raster_queue, frame) != FVM_OK)
    {
        release_raster(frame);
        return 0;
    }
    view->raster_pending = 1;
    view->detached_scene = scene;
    view->detached_inputs = view->seen_input;
    return 1;
}

/* EN: Move the owner's spare buffer into one detached patch. Only its dirty rectangle
 * will be presented. Concurrent jobs acquire distinct storage.
 * RU: Передать свободный буфер заданию. Показать только изменённый участок.
 * Одновременные задания получают раздельную память. */
static void acquire_patch_pixels(FVM_PairedView *view, PairedRasterFrame *frame)
{
    const size_t bytes = frame->surface.stride * frame->surface.height;
    if (view->patch_bytes != bytes)
    {
        free(view->patch_pixels);
        view->patch_pixels = NULL;
    }
    frame->surface.pixels = view->patch_pixels ? view->patch_pixels : malloc(bytes);
    view->patch_pixels = NULL;
}


/* EN: Keep at most one scratch surface after the owner's final read. A second
 * completion or an obsolete size is released by release_raster.
 * RU: После последнего чтения оставить у владельца один рабочий буфер.
 * Второй результат или устаревший размер освободит release_raster. */
static void recycle_patch_pixels(FVM_PairedView *view, PairedRasterFrame *frame)
{
    const size_t bytes = frame->surface.stride * frame->surface.height;
    if (!view->patch_pixels && bytes == view->surface.stride * view->surface.height)
    {
        view->patch_pixels = frame->surface.pixels;
        view->patch_bytes = bytes;
        frame->surface.pixels = NULL;
    }
}

#include "player_view_camera.inc"
#include "player_view_damage_raster.inc"

/* EN: Submit only copied screen displacement and a borrowed detached tree or cached planes.
 * RU: Передать только экранный сдвиг и заимствованные независимые слои или дерево. */
static int submit_drag(FVM_PairedView *view)
{
    PairedRasterFrame *frame = calloc(1, sizeof(*frame));
    if (!frame)
    {
        return 0;
    }
    frame->owner = view->input_serial;
    frame->scene = view->displayed_scene;
    frame->drag_key = view->drag_key;
    frame->drag_epoch = view->drag_epoch;
    frame->dx = view->drag_dx;
    frame->dy = view->drag_dy;
    frame->drag_source = view->displayed_recording;
    frame->hidden = view->drag_hidden;
    frame->resize = view->drag_resize;
    frame->previous_drag.dx = view->drag_painted_x;
    frame->previous_drag.dy = view->drag_painted_y;
    frame->previous_drag.hidden = view->drag_painted_hidden;
    frame->previous_drag.resize = view->drag_shown && view->drag_painted_resize;
    frame->drag_layers = view->drag_layers_epoch == view->drag_epoch ? view->drag_layers : NULL;
    frame->surface = view->surface;
    acquire_patch_pixels(view, frame);
    if (!frame->surface.pixels || fvm_render_queue_submit(view->drag_queue, frame) != FVM_OK)
    {
        release_raster(frame);
        return 0;
    }
    view->drag_pending = 1;
    return 1;
}


/* EN: Match the current release to the composite actually displayed. Adopt
 * the pane positions only once the preview worker no longer reads its tiles.
 * RU: Сопоставить отпускание с реально показанным кадром. Принять позиции
 * лишь после завершения чтения плиток потоком предпросмотра. */
static void accept_drop(FVM_PairedView *view, unsigned long scene)
{
    if (view->drag_key && !view->drag_resize && !view->drag_pending && view->drag_drop_revision == scene && scene &&
        view->drag_shown && view->drag_painted_x == view->drag_dx &&
        view->drag_painted_y == view->drag_dy && view->drag_painted_hidden == view->drag_hidden)
    {
        FVM_MovieDrag *layers = view->drag_layers_epoch == view->drag_epoch ? view->drag_layers : NULL;
        fvm_movie_drag_place(view->displayed_recording, view->drag_key, view->drag_drop_x, view->drag_drop_y,
            view->drag_dx, view->drag_dy, view->drag_hidden, layers);
        view->drag_reuse_key = layers && !view->drag_hidden ? view->drag_key : 0;
        view->displayed_scene = scene;
        view->painted_revision = scene;
        cancel_drag(view, 0);
    }
}


/* EN: Accept the completed frame when its hit geometry is still current.
 * RU: Принять готовый кадр, если его геометрия для ввода ещё актуальна. */
static int take_raster(FVM_PairedView *view, FVM_Context *context, unsigned long scene, unsigned long revision,
    int preview)
{
    PairedRasterFrame *frame;
    FVM_Result rendered, result;
    void *job;
    unsigned int bounds[4];
    int success = 1;
    FVM_RenderQueue *queue = preview ? view->drag_queue : view->raster_queue;
    int *pending = preview ? &view->drag_pending : &view->raster_pending;
    result = fvm_render_queue_take(queue, &job, &rendered, 0);
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND;
    }
    *pending = 0;
    if (!preview)
    {
        view->detached_scene = 0;
    }
    frame = job;
    if (frame->drag_key)
    {
        if (frame->owner == view->input_serial && frame->scene == view->displayed_scene &&
            frame->drag_epoch == view->drag_epoch)
        {
            if (rendered != FVM_OK)
            {
                cancel_drag(view, 1);
            }
            else
            {
                if (frame->prepared)
                {
                    fvm_movie_drag_destroy(view->drag_layers);
                    view->drag_layers = frame->prepared;
                    view->drag_layers_epoch = frame->drag_epoch;
                    frame->prepared = NULL;
                }
                if (frame->hidden == view->drag_hidden &&
                    (!view->drag_drop_revision || (frame->dx == view->drag_dx && frame->dy == view->drag_dy)))
                {
                    success = fvm_desktop_window_present_region(view->window, &frame->surface, frame->drag_damage);
                    if (success && view->trace_frames)
                    {
                        fprintf(stderr, "FVM_PAIRED_%s %u %d %d\n", frame->resize ? "RESIZE" : "DRAG",
                            frame->drag_key, frame->dx, frame->dy);
                    }
                    view->drag_painted_x = frame->dx;
                    view->drag_painted_y = frame->dy;
                    view->drag_painted_hidden = frame->hidden;
                    view->drag_painted_resize = frame->resize;
                    view->drag_shown = 1;
                }
            }
        }
        recycle_patch_pixels(view, frame);
        release_raster(frame);
        return success;
    }
    if (frame->camera_from)
    {
        success = take_camera(view, context, frame, rendered, scene);
        release_raster(frame);
        return success;
    }
    if (frame->pane_slot)
    {
        success = take_damage(view, context, frame, rendered, scene);
        recycle_patch_pixels(view, frame);
        release_raster(frame);
        return success;
    }
    if (frame->owner == view->input_serial && frame->scene == scene &&
        (frame->revision > view->painted_revision ||
            (view->editor_recover_scene && frame->revision == view->painted_revision && frame->scene != view->displayed_scene)) &&
        frame->revision <= revision &&
        (!frame->scoped || (frame->revision == revision && frame->presented_inputs == view->seen_input)))
    {
        size_t bytes = frame->surface.stride * frame->surface.height;
        const double present_start = paired_frame_start(view);
        success = rendered == FVM_OK &&
            (!resize_policy(context, bounds) ||
                fvm_desktop_window_canvas(view->window, frame->surface.width, frame->surface.height)) &&
            (view->camera_cache_from || frame->scoped
                ? fvm_desktop_window_present_delta(view->window, &frame->surface, bytes, 0)
                : fvm_desktop_window_present(view->window, &frame->surface, bytes));
        if (success)
        {
            double presented;
            view->editor_recover_scene = 0;
            paired_frame_finish(frame->capture_ms);
            if (present_start > 0 && fvm_port_monotonic_ms(&presented))
            {
                fprintf(stderr, "FVM_PAIRED_PHASES walk=%.3f raster=%.3f compose=%.3f sdl=%.3f reused=%lu scoped=%d fixed_reused=%d\n",
                    frame->walk_ms, frame->raster_stats.raster_ms, frame->raster_stats.compose_ms,
                    presented - present_start, (unsigned long)fvm_movie_raster_reused_panes(frame->recording),
                    frame->scoped, fvm_movie_raster_reused_project_rows(frame->recording));
            }
            release_camera(view);
            view->painted_revision = frame->revision;
            view->presented_inputs = frame->presented_inputs;
            view->displayed_scene = frame->scene;
            ++view->activity;
            fvm_movie_drag_destroy(view->drag_layers);
            view->drag_layers = NULL;
            view->drag_reuse_key = 0;
            fvm_movie_raster_destroy(view->displayed_recording);
            view->displayed_recording = frame->recording;
            frame->recording = NULL;
            free(view->retained_pixels.pixels);
            view->retained_pixels = frame->surface;
            frame->surface.pixels = NULL;
        }
    }
    release_raster(frame);
    return success;
}


/* EN: Show ready pane work and bounded ink before timers, input dispatch and GC.
 * The owner excludes previews that borrow the desktop. On stale geometry leave
 * recovery to present_async. Return zero only on native presentation failure.
 * RU: Показать готовые панели и ограниченный участок мазка до таймеров, ввода
 * и GC. Владелец исключает другие предпросмотры. Устаревшую геометрию
 * восстановит present_async. Ноль означает ошибку нативного показа. */
static int present_input_damage(FVM_PairedView *view, FVM_Context *context, int *wait_ms)
{
    unsigned long scene, revision;
    if (!view->damage_count || view->camera_revision || view->drag_key || view->drag_pending)
    {
        return 1;
    }
    scene = input_revision(context, "sceneRevision");
    if (scene != view->displayed_scene)
    {
        return 1;
    }
    revision = input_revision(context, "frameRevision");
    if (view->raster_pending && !take_raster(view, context, scene, revision, 0))
    {
        return 0;
    }
    if (!view->raster_pending && view->ink.count)
    {
        int result = submit_damage(view, context, revision, scene);
        if (result < 0)
        {
            view->painted_revision = 0;
        }
        if (result == 2)
        {
            *wait_ms = 0;
        }
    }
    return 1;
}


/* EN: Poll SDL before running secondary owner work after a priority tab presentation.
 * RU: После показа приоритетной вкладки опросить SDL до второстепенной работы владельца. */
static int yield_after_tab(FVM_PairedView *view, int *wait_ms)
{
    if (!view->tab_presented)
    {
        return 0;
    }
    view->tab_presented = 0;
    *wait_ms = 0;
    return 1;
}

#include "player_view_raster_schedule.inc"


/* EN: Offer a capture transition to the movie before servicing callbacks or the wire.
 * RU: Предложить фильму переход захвата до обслуживания колбэков и транспорта. */
static FVM_Result dispatch_gesture(FVM_Context *context, FVM_Object *root, void *state)
{
    FVM_Value handler, result;
    (void)state;
    if (fvm_object_get(context, root, "onDesktopGesture", &handler) == FVM_OK &&
        handler.type == FVM_VALUE_OBJECT)
    {
        return fvm_function_invoke(context, handler.object, root, 0, NULL, &result);
    }
    return FVM_OK;
}
