/* Copyright (c) 2026 bhgv
 * EN: Submit detached table translations through the ordinary view paint queue.
 * RU: Передавать независимые сдвиги стола в штатную очередь отрисовки.
 */


/* EN: Release returned planes before their detached recording.
 * RU: Освободить возвращённые слои перед их независимой записью. */
static void release_camera(FVM_PairedView *view)
{
    fvm_movie_camera_destroy(view->camera);
    fvm_movie_raster_destroy(view->camera_source);
    view->camera = NULL;
    view->camera_source = NULL;
    view->camera_base = NULL;
    view->camera_cache_from = 0;
}


/* EN: Copy the outline and give the worker exclusive use of the table cache.
 * A compatible, displayed recording is reused until another scene is published.
 * RU: Скопировать рамку и передать кэш стола рабочему потоку. Совместимая
 * показанная запись используется до публикации другого снимка. */
static int submit_camera(FVM_PairedView *view, FVM_Context *context, FVM_Object *root,
    unsigned long revision, unsigned long scene)
{
    FVM_Affine viewport;
    FVM_Value host, outline;
    FVM_RasterColor background = {255, 255, 255, 255};
    FVM_Result result;
    PairedRasterFrame *frame;
    double start = paired_frame_start(view);
    if (!view->camera_from || view->camera_revision != revision || view->camera_failed ||
        scene != view->displayed_scene)
    {
        return 0;
    }
    result = fvm_stage_get_background(context, &background);
    if ((result != FVM_OK && result != FVM_NOT_FOUND) || !stage_surface(view, context, &viewport) ||
        fvm_get_global(context, "hostInput", &host) != FVM_OK || host.type != FVM_VALUE_OBJECT ||
        fvm_object_get(context, host.object, "cameraIndicator", &outline) != FVM_OK || outline.type != FVM_VALUE_OBJECT)
    {
        return 0;
    }
    frame = calloc(1, sizeof(*frame));
    if (!frame)
    {
        return 0;
    }
    frame->capture_ms = start;
    frame->owner = view->input_serial;
    frame->scene = scene;
    frame->revision = revision;
    frame->camera_from = view->camera_from;
    frame->settling = view->camera_settling;
    frame->camera_x = view->camera_x + viewport.x0;
    frame->camera_y = view->camera_y + viewport.y0;
    frame->surface = view->surface;
    frame->surface.pixels = malloc(frame->surface.stride * frame->surface.height);
    if (!frame->surface.pixels ||
        fvm_movie_raster_capture(context, outline.object, &viewport, frame->surface.width, frame->surface.height,
            background, &frame->recording) != FVM_OK)
    {
        release_raster(frame);
        return 0;
    }
    if (view->camera_cache_from == frame->camera_from)
    {
        frame->camera = view->camera;
        frame->camera_base = view->camera_base;
        frame->camera_source = view->camera_source;
        view->camera = NULL;
        view->camera_source = NULL;
        view->camera_base = NULL;
        view->camera_cache_from = 0;
    }
    else
    {
        release_camera(view);
        if (view->painted_revision == frame->camera_from && fvm_movie_camera_usable(view->displayed_recording))
        {
            frame->camera_base = view->displayed_recording;
        }
        else if (fvm_movie_raster_capture(context, root, &viewport, frame->surface.width, frame->surface.height,
            background, &frame->camera_source) == FVM_OK && fvm_movie_camera_usable(frame->camera_source))
        {
            frame->camera_base = frame->camera_source;
        }
    }
    if (!frame->camera_base || fvm_render_queue_submit(view->raster_queue, frame) != FVM_OK)
    {
        release_raster(frame);
        view->camera_failed = 1;
        return 0;
    }
    view->raster_pending = 1;
    return 1;
}


/* EN: Present a current preview and keep its work for the next exposed strips.
 * RU: Показать актуальный предпросмотр и оставить его для дорисовки полос. */
static int take_camera(FVM_PairedView *view, FVM_Context *context, PairedRasterFrame *frame,
    FVM_Result rendered, unsigned long scene)
{
    unsigned int bounds[4];
    int adopt;
    if (frame->owner != view->input_serial || frame->scene != scene ||
        !view->camera_revision || frame->camera_from != view->camera_from)
    {
        return 1;
    }
    adopt = frame->settling && view->camera_settling && frame->revision == view->camera_revision;
    if (rendered != FVM_OK || (adopt && !frame->settled))
    {
        view->camera_failed = 1;
        view->camera_revision = 0;
        return 1;
    }
    if ((resize_policy(context, bounds) &&
        !fvm_desktop_window_canvas(view->window, frame->surface.width, frame->surface.height)) ||
        !(frame->camera_damage[0] >= 0
            ? fvm_desktop_window_present_region(view->window, &frame->surface, frame->camera_damage)
            : fvm_desktop_window_present_delta(view->window, &frame->surface,
                frame->surface.stride * frame->surface.height, 1)))
    {
        return 0;
    }
    paired_frame_finish(frame->capture_ms);
    if (view->trace_frames)
    {
        fprintf(stderr, "FVM_PAIRED_CAMERA %s %.0f %.0f\n", adopt ? "settle" : "move", frame->camera_x, frame->camera_y);
    }
    if (adopt)
    {
        FVM_Value host, empty;
        fvm_value_undefined(&empty);
        if (fvm_get_global(context, "hostInput", &host) == FVM_OK && host.type == FVM_VALUE_OBJECT)
        {
            (void)fvm_object_set(context, host.object, "cameraIndicator", &empty);
        }
        fvm_movie_drag_destroy(view->drag_layers);
        view->drag_layers = NULL;
        view->drag_reuse_key = 0;
        fvm_movie_camera_destroy(frame->camera);
        frame->camera = NULL;
        fvm_movie_raster_destroy(view->displayed_recording);
        view->displayed_recording = frame->settled;
        frame->settled = NULL;
        view->camera_revision = 0;
        view->camera_settling = 0;
    }
    else
    {
        view->camera = frame->camera;
        view->camera_base = frame->camera_base;
        view->camera_source = frame->camera_source;
        view->camera_cache_from = frame->camera_from;
        frame->camera = NULL;
        frame->camera_source = NULL;
    }
    view->painted_revision = frame->revision;
    ++view->activity;
    return 1;
}
