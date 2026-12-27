/* Copyright (c) 2026 bhgv
 * EN: Present raster jobs on the SDL owner while FlashVM continues dispatching.
 * RU: Показывать результаты растера у владельца SDL, пока FlashVM обрабатывает события.
 */
#define PAIRED_DRAG_PREVIEW_MS 8.0 /* Native motion coalescing interval, independent of the SWF clock. */

typedef struct PairedRasterFrame
{
    double capture_ms;                  /* Monotonic capture start, zero if timing is disabled. */
    double walk_ms;                     /* Elapsed owner-side display traversal and recording. */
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
        return fvm_movie_raster_patch_desktop_rect(frame->recording, &frame->surface, frame->pane_edges);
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
    return 1;
}

#include "player_view_camera.inc"
#include "player_view_damage_raster.inc"

/* EN: Submit only copied screen displacement and a borrowed detached tree or cached planes.
 * RU: Передать только экранный сдвиг и заимствованные независимые слои или дерево. */
static int submit_drag(FVM_PairedView *view)
{
    PairedRasterFrame *frame = calloc(1, sizeof(*frame));
    size_t bytes = view->surface.stride * view->surface.height;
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
    if (view->drag_bytes != bytes)
    {
        free(view->drag_pixels);
        view->drag_pixels = NULL;
    }
    frame->surface.pixels = view->drag_pixels ? view->drag_pixels : malloc(bytes);
    view->drag_pixels = NULL;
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
        view->drag_pixels = frame->surface.pixels;
        view->drag_bytes = frame->surface.stride * frame->surface.height;
        frame->surface.pixels = NULL;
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
        release_raster(frame);
        return success;
    }
    if (frame->owner == view->input_serial && frame->scene == scene &&
        frame->revision > view->painted_revision && frame->revision <= revision &&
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


/* EN: Create one persistent queue and connect its wake before submitting work.
 * RU: Создать постоянную очередь и подключить сигнал до отправки задания. */
static int ensure_raster_queue(FVM_PairedView *view, FVM_RenderQueue **queue)
{
    if (!*queue)
    {
        if (fvm_render_queue_create(1, execute_raster, release_raster, queue) != FVM_OK)
        {
            return 0;
        }
        fvm_render_queue_notify(*queue, view->notify, view->notify_state);
    }
    return 1;
}


/* EN: Schedule previews independently of complete scenes. Presentation and
 * the handoff of the displayed recording belong to the SDL owner.
 * RU: Планировать предпросмотр независимо от полной сцены. Показ и передача
 * владения показанной записью выполняются владельцем SDL. */
static int present_async(FVM_PairedView *view, FVM_Context *context, FVM_Object *root,
    unsigned long revision, int *wait_ms)
{
    unsigned long scene = input_revision(context, "sceneRevision");
    unsigned long shown = view->painted_revision;
    int damage;
    if (!ensure_raster_queue(view, &view->raster_queue) ||
        !ensure_raster_queue(view, &view->drag_queue))
    {
        return 0;
    }
    if (scene != view->displayed_scene && scene != view->drag_drop_revision)
    {
        cancel_drag(view, 0);
    }
    if (view->drag_pending && !take_raster(view, context, scene, revision, 1))
    {
        return 0;
    }
    accept_drop(view, scene);
    if (view->drag_key)
    {
        if (!view->drag_pending &&
            (view->drag_dx != view->drag_painted_x || view->drag_dy != view->drag_painted_y ||
             view->drag_hidden != view->drag_painted_hidden || !view->drag_shown))
        {
            double now;
            if (!fvm_port_monotonic_ms(&now))
            {
                return 0;
            }
            if (!view->drag_released && view->drag_shown && now < view->drag_deadline)
            {
                double remaining = view->drag_deadline - now;
                int delay = (int)remaining;
                delay += delay < remaining;
                if (*wait_ms < 0 || delay < *wait_ms)
                {
                    *wait_ms = delay;
                }
            }
            else
            {
                view->drag_deadline = now + PAIRED_DRAG_PREVIEW_MS;
                if (!submit_drag(view))
                {
                    return 0;
                }
            }
        }
    }
    else if (!view->drag_pending)
    {
        /* A pending preview still borrows the old displayed recording. */
        if (view->raster_pending && !take_raster(view, context, scene, revision, 0))
        {
            return 0;
        }
        if (!view->raster_pending)
        {
            damage = submit_damage(view, context, revision, scene);
            if (damage == 2)
            {
                *wait_ms = 0;
            }
            if (damage < 0 || (!damage && revision != view->painted_revision &&
                !submit_camera(view, context, root, revision, scene)))
            {
                if (damage < 0)
                {
                    /* A settled camera can already have acknowledged this revision. */
                    view->painted_revision = 0;
                }
                if (view->camera_revision || view->camera_failed)
                {
                    FVM_Value host;
                    view->camera_revision = 0;
                    view->camera_settling = 0;
                    view->camera_failed = 0;
                    if (fvm_get_global(context, "hostInput", &host) == FVM_OK && host.type == FVM_VALUE_OBJECT)
                    {
                        discard_damage(view, context, host.object);
                        if (view->camera_repaint == PAIRED_CAMERA_REPAINT_SCENE)
                        {
                            if (input_number(context, host.object, "sceneRevision", revision) != FVM_OK)
                            {
                                return 0;
                            }
                            scene = revision;
                        }
                    }
                    view->camera_repaint = 0;
                }
                if (!submit_raster(view, context, root, revision, scene))
                {
                    return 0;
                }
            }
        }
    }
    if (shown != view->painted_revision)
    {
        *wait_ms = 0;
    }
    return 1;
}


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
