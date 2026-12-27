/* Copyright (c) 2026 bhgv
 * EN: Rasterize the left shelf independently of the selected editor.
 * RU: Растеризовать левую полку независимо от выбранного редактора.
 */

static int stage_surface(FVM_PairedView *, FVM_Context *, FVM_Affine *);
static double paired_frame_start(const FVM_PairedView *);
static void paired_frame_finish(double);

typedef struct PairedShelfRaster
{
    FVM_MovieRaster *strip; /* Detached strip commands and, on completion, its tile. */
    unsigned long owner;   /* Input owner identity. */
    unsigned long scene;   /* Scene supplying the fixed strip bounds. */
    double capture_ms;     /* Optional timestamp at owner capture. */
} PairedShelfRaster;


/* EN: Dispose of replaced commands or the superseded strip's pixels.
 * RU: Освободить замещённые команды или пиксели прежней полосы. */
static void release_shelf_cards(void *job)
{
    PairedShelfRaster *shelf = job;
    fvm_movie_raster_destroy(shelf->strip);
    free(shelf);
}


/* EN: Rasterize only the detached strip. The editor uses a different queue.
 * RU: Растеризовать только независимую полосу. У редактора своя очередь. */
static FVM_Result render_shelf_cards(void *job)
{
    PairedShelfRaster *shelf = job;
    return fvm_movie_raster_draw_shelf(shelf->strip);
}


/* EN: Copy shelf paints on the VM owner and replace unstarted shelf work.
 * RU: Записать команды полки у владельца VM и заменить работу, ещё не начатую потоком. */
static int submit_shelf_cards(FVM_PairedView *view, FVM_Context *context, FVM_Object *clip)
{
    PairedShelfRaster *shelf;
    FVM_Affine viewport;
    const unsigned long scene = input_revision(context, "sceneRevision");
    const FVM_RasterColor background = {0, 0, 0, 0};
    if (!view->stage_bound || !view->painted || view->stage_rebound || !scene ||
        view->drag_key || view->camera_revision ||
        !fvm_movie_raster_has_shelf(view->displayed_recording) || !stage_surface(view, context, &viewport))
    {
        return 0;
    }
    if (!view->shelf_queue)
    {
        if (fvm_render_queue_create(1, render_shelf_cards, release_shelf_cards, &view->shelf_queue) != FVM_OK)
        {
            return 0;
        }
        fvm_render_queue_notify(view->shelf_queue, view->notify, view->notify_state);
    }
    shelf = calloc(1, sizeof(*shelf));
    if (!shelf)
    {
        return 0;
    }
    shelf->owner = view->input_serial;
    shelf->scene = scene;
    shelf->capture_ms = paired_frame_start(view);
    if (fvm_movie_raster_capture(context, clip, &viewport, view->surface.width, view->surface.height,
        background, &shelf->strip) != FVM_OK || fvm_render_queue_submit(view->shelf_queue, shelf) != FVM_OK)
    {
        release_shelf_cards(shelf);
        return 0;
    }
    return 1;
}


/* EN: Blend the ready strip into the current desktop after its editor work.
 * A pending editor may have borrowed the previous fixed tile. Waiting here
 * means leaving the shelf result queued, without blocking either worker.
 * RU: Принять полосу поверх текущего стола после работы редактора. Пока
 * редактор использует прежнюю плитку, оставить результат полки в очереди. */
static int take_shelf_cards(FVM_PairedView *view, FVM_Context *context)
{
    PairedShelfRaster *shelf;
    FVM_Result rendered;
    void *job;
    int edges[4], success = 1;
    if (!view->shelf_queue || view->drag_key || view->drag_pending || view->camera_revision ||
        view->raster_pending ||
        fvm_render_queue_take(view->shelf_queue, &job, &rendered, 0) != FVM_OK)
    {
        return 1;
    }
    shelf = job;
    if (shelf->owner == view->input_serial && shelf->scene == view->displayed_scene &&
        shelf->scene == input_revision(context, "sceneRevision"))
    {
        if (rendered == FVM_OK && fvm_movie_raster_adopt_shelf(
            view->displayed_recording, shelf->strip, &view->surface, edges))
        {
            fvm_movie_drag_destroy(view->drag_layers);
            view->drag_layers = NULL;
            view->drag_reuse_key = 0;
            success = fvm_desktop_window_present_region(view->window, &view->surface, edges);
            if (success && view->trace_frames)
            {
                paired_frame_finish(shelf->capture_ms);
                fputs("FVM_PAIRED_TAB_SHELF\n", stderr);
            }
        }
        else
        {
            view->painted = 0;
            ++view->activity;
        }
    }
    release_shelf_cards(shelf);
    return success;
}
