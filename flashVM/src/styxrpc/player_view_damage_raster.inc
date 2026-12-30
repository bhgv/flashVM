/* Copyright (c) 2026 bhgv
 * EN: Rasterize queued visible pane changes on the desktop worker.
 * RU: Растеризовать видимые изменения из очереди в рабочем потоке.
 */


/* EN: Intersect the queued pane change with the native output extent. Return
 * whether the change is visible, and whether it is entirely inside the output.
 * RU: Пересечь изменение панели с границами вывода. Вернуть видимость и
 * указать, попало ли всё изменение в вывод. */
static int visible_damage(const PairedDamage *entry, const FVM_RasterSurface *surface, int rect[4], int *complete)
{
    const FVM_DesktopDamage *bounds = &entry->bounds;
    int left = bounds->x;
    int top = bounds->y;
    int right = left + (int)bounds->width;
    int bottom = top + (int)bounds->height;
    if (entry->bounded)
    {
        left += entry->dirty[0] > 0 ? entry->dirty[0] : 0;
        top += entry->dirty[1] > 0 ? entry->dirty[1] : 0;
        if (entry->dirty[2] < (int)bounds->width)
        {
            right = bounds->x + entry->dirty[2];
        }
        if (entry->dirty[3] < (int)bounds->height)
        {
            bottom = bounds->y + entry->dirty[3];
        }
    }
    rect[0] = left < 0 ? 0 : left;
    rect[1] = top < 0 ? 0 : top;
    rect[2] = right < (int)surface->width ? right : (int)surface->width;
    rect[3] = bottom < (int)surface->height ? bottom : (int)surface->height;
    *complete = left == rect[0] && top == rect[1] && right == rect[2] && bottom == rect[3];
    return bounds->width && bounds->height && rect[0] < rect[2] && rect[1] < rect[3];
}


/* EN: Capture only the visible queued clip and transfer its detached paint to the worker.
 * RU: Записать только выбранный видимый клип и передать его команды рабочему потоку. */
static int submit_visible_damage(FVM_PairedView *view, FVM_Context *context, FVM_Object *host,
    const FVM_Affine *viewport, const PairedDamage *entry, const int rect[4], int complete,
    unsigned long revision, unsigned long scene)
{
    FVM_Value clip, mark;
    FVM_RasterColor background = {255, 255, 255, 255};
    PairedRasterFrame *frame;
    int replace;
    double captured, start = paired_frame_start(view);
    double capture_cpu = start > 0 ? paired_thread_cpu() : -1;
    if (!damage_clip(context, host, entry->slot, &clip))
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
    frame->pane_slot = entry->slot + 1U;
    frame->presented_inputs = view->seen_input;
    frame->pane_serial = entry->serial;
    memcpy(frame->pane_edges, rect, sizeof(frame->pane_edges));
    frame->pane_coverage[0] = rect[0] - entry->bounds.x;
    frame->pane_coverage[1] = rect[1] - entry->bounds.y;
    frame->pane_coverage[2] = rect[2] - entry->bounds.x;
    frame->pane_coverage[3] = rect[3] - entry->bounds.y;
    frame->pane_complete = complete;
    frame->surface = view->surface;
    acquire_patch_pixels(view, frame);
    replace = fvm_object_get(context, clip.object, "_dragRasterKey", &mark) == FVM_OK &&
        mark.type == FVM_VALUE_NUMBER && mark.number == entry->key;
    if (!frame->surface.pixels || fvm_movie_raster_capture(context, clip.object, viewport,
        frame->surface.width, frame->surface.height, background, &frame->recording) != FVM_OK)
    {
        release_raster(frame);
        return 0;
    }
    if (start > 0 && fvm_port_monotonic_ms(&captured))
    {
        double captured_cpu = paired_thread_cpu();
        frame->walk_ms = captured - start;
        frame->walk_cpu = captured_cpu >= capture_cpu && capture_cpu >= 0 ? captured_cpu - capture_cpu : -1;
    }
    if (!fvm_movie_raster_overlay_at(frame->recording, view->displayed_recording, &entry->bounds, replace) ||
        fvm_render_queue_submit(view->raster_queue, frame) != FVM_OK)
    {
        release_raster(frame);
        return 0;
    }
    view->raster_pending = 1;
    view->detached_scene = 0;
    if (entry->editor_input != PAIRED_PANE_PREVIEW && scene != view->displayed_scene)
    {
        view->editor_recover_scene = 1;
    }
    return 1;
}


/* EN: Stamp the bounded batch on the owner when no raster job borrows
 * the tile. Return zero for vector recovery or -1 on failed SDL presentation.
 * RU: Нанести порцию у владельца, пока рабочие потоки не используют плитку.
 * Вернуть ноль для векторного пути или -1 при ошибке показа SDL. */
static int present_ink_damage(FVM_PairedView *view, const PairedDamage *entry, const int rect[4])
{
    PairedInk *ink = &view->ink;
    if (!ink->count || ink->key != entry->key || ink->serial != entry->serial)
    {
        return 0;
    }
    fvm_movie_drag_destroy(view->drag_layers);
    view->drag_layers = NULL;
    view->drag_reuse_key = 0;
    if (!fvm_movie_raster_ink(view->displayed_recording, &entry->bounds, &ink->raster,
        ink->stroke, ink->rgb, ink->radius, ink->segments, ink->count, &view->surface, rect))
    {
        return 0;
    }
    ink->count = 0;
    ink->area = 0;
    return fvm_desktop_window_present_region(view->window, &view->surface, rect) ? 1 : -1;
}


/* EN: Take the oldest visible entry after settling. Offscreen entries remain dirty
 * until a later viewport exposes them. Return -1 to request a full recovery frame.
 * RU: Взять первое видимое изменение после остановки. Невидимые записи остаются
 * в очереди до появления в окне. Вернуть -1, если нужен полный кадр. */
static int submit_damage(FVM_PairedView *view, FVM_Context *context, unsigned long revision, unsigned long scene)
{
    FVM_Value host;
    FVM_Affine viewport;
    unsigned i;
    if (!view->damage_count || view->camera_revision || view->camera_failed)
    {
        return 0;
    }
    if ((scene != view->displayed_scene && !priority_editor_pending(view)) || !stage_surface(view, context, &viewport) ||
        fvm_get_global(context, "hostInput", &host) != FVM_OK || host.type != FVM_VALUE_OBJECT)
    {
        return -1;
    }
    for (i = 0; i < view->damage_count; ++i)
    {
        PairedDamage *entry = view->damage + i;
        int rect[4];
        int complete;
        if (!fvm_movie_raster_pane_damage(view->displayed_recording, entry->key, &entry->bounds))
        {
            discard_damage(view, context, host.object);
            return -1;
        }
        if (visible_damage(entry, &view->surface, rect, &complete))
        {
            if (entry->painted == entry->serial &&
                rect[0] - entry->bounds.x >= entry->covered[0] && rect[1] - entry->bounds.y >= entry->covered[1] &&
                rect[2] - entry->bounds.x <= entry->covered[2] && rect[3] - entry->bounds.y <= entry->covered[3])
            {
                continue;
            }
            if (view->ink.count && view->ink.key == entry->key)
            {
                int ink = complete && viewport.x0 == 0 && viewport.y0 == 0 ?
                    present_ink_damage(view, entry, rect) : 0;
                if (ink > 0)
                {
                    retire_damage(view, context, host.object, i);
                    if (!view->damage_count)
                    {
                        view->painted_revision = revision;
                    }
                    ++view->activity;
                    return 2;
                }
                reset_ink(view);
                if (ink < 0)
                {
                    discard_damage(view, context, host.object);
                    return -1;
                }
            }
            if (submit_visible_damage(view, context, host.object, &viewport, entry, rect, complete, revision, scene))
            {
                return 1;
            }
            discard_damage(view, context, host.object);
            return -1;
        }
    }
    if (view->painted_revision != revision)
    {
        view->painted_revision = revision;
        ++view->activity;
    }
    return 1;
}


/* EN: Present a current pane patch. A growing preview may show intermediate
 * results from the same queue entry while newer samples wait for the worker.
 * RU: Показать актуальный участок панели. Растущий предпросмотр может показать
 * промежуточный кадр той же записи, пока новые точки ждут рабочего потока. */
static int take_damage(FVM_PairedView *view, FVM_Context *context, PairedRasterFrame *frame,
    FVM_Result rendered, unsigned long scene)
{
    FVM_Value host;
    PairedDamage *entry;
    unsigned at = 0;
    double present_start, presented;
    while (at < view->damage_count && view->damage[at].slot + 1U != frame->pane_slot)
    {
        ++at;
    }
    if (at == view->damage_count || frame->owner != view->input_serial || frame->scene != scene ||
        view->camera_revision ||
        view->surface.width != frame->surface.width || view->surface.height != frame->surface.height)
    {
        return 1;
    }
    entry = view->damage + at;
    if (entry->serial != frame->pane_serial &&
        (!entry->progressive || frame->pane_serial < entry->first || frame->pane_serial > entry->serial))
    {
        return 1;
    }
    if (fvm_get_global(context, "hostInput", &host) != FVM_OK || host.type != FVM_VALUE_OBJECT)
    {
        return 0;
    }
    if (rendered != FVM_OK)
    {
        discard_damage(view, context, host.object);
        view->painted_revision = 0;
        return 1;
    }
    present_start = paired_frame_start(view);
    if (!fvm_desktop_window_present_region(view->window, &frame->surface, frame->pane_edges))
    {
        return 0;
    }
    presented = paired_frame_start(view);
    paired_frame_finish(frame->capture_ms);
    if (view->trace_frames)
    {
        fprintf(stderr, "FVM_PAIRED_PANE_FRAME %u\n", entry->key);
        if (entry->editor_input == PAIRED_PANE_TAB)
        {
            fprintf(stderr, "FVM_PAIRED_TAB_EDITOR %u\n", entry->key);
            fprintf(stderr, "FVM_PAIRED_TAB_CAPTURE %.3f\n", frame->walk_ms);
            if (frame->capture_ms > 0 && frame->pane_started >= frame->capture_ms + frame->walk_ms &&
                frame->pane_finished >= frame->pane_started && present_start >= frame->pane_finished &&
                presented >= present_start)
            {
                fprintf(stderr, "FVM_PAIRED_TAB_PHASES submit=%.3f worker=%.3f ready=%.3f sdl=%.3f\n",
                    frame->pane_started - frame->capture_ms - frame->walk_ms, frame->pane_finished - frame->pane_started,
                    present_start - frame->pane_finished, presented - present_start);
                fprintf(stderr, "FVM_PAIRED_TAB_CPU capture=%.3f worker=%.3f\n", frame->walk_cpu, frame->pane_cpu);
            }
            if (fvm_movie_raster_patch_reused_bitmap(frame->recording))
            {
                fprintf(stderr, "FVM_PAIRED_TAB_BITMAP %u\n", entry->key);
            }
            if (fvm_movie_raster_reused_crops(frame->recording))
            {
                fprintf(stderr, "FVM_PAIRED_GUTTER_BITMAP %u\n", entry->key);
            }
        }
        else if (entry->editor_input == PAIRED_PANE_VIEWPORT && entry->bounded)
        {
            fprintf(stderr, "FVM_PAIRED_TEXT_VIEWPORT %u %d %d %d %d\n", entry->key,
                frame->pane_edges[0], frame->pane_edges[1], frame->pane_edges[2], frame->pane_edges[3]);
        }
        else if (entry->settled_editor)
        {
            fprintf(stderr, "FVM_PAIRED_EDITOR_PATCH %u\n", entry->key);
        }
    }
    if (entry->editor_input != PAIRED_PANE_PREVIEW && entry->serial == frame->pane_serial)
    {
        view->presented_inputs = frame->presented_inputs;
        view->tab_presented = entry->editor_input == PAIRED_PANE_TAB;
    }
    if (frame->pane_complete && entry->serial == frame->pane_serial)
    {
        retire_damage(view, context, host.object, at);
    }
    else
    {
        entry->painted = frame->pane_serial;
        memcpy(entry->covered, frame->pane_coverage, sizeof(frame->pane_coverage));
        if (entry->serial != frame->pane_serial && at + 1 < view->damage_count)
        {
            PairedDamage pending = *entry;
            memmove(entry, entry + 1, (view->damage_count - at - 1) * sizeof(*entry));
            view->damage[view->damage_count - 1] = pending;
        }
    }
    fvm_movie_drag_destroy(view->drag_layers);
    view->drag_layers = NULL;
    view->drag_reuse_key = 0;
    fvm_movie_raster_destroy(view->displayed_recording);
    view->displayed_recording = frame->recording;
    frame->recording = NULL;
    if (!view->damage_count)
    {
        view->painted_revision = frame->revision;
        if (view->drag_event_pending || fvm_desktop_window_has_input(view->window))
        {
            ++view->activity;
        }
    }
    return 1;
}
