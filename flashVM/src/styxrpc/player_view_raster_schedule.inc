/* Copyright (c) 2026 bhgv
 * EN: Schedule paired desktop raster and preview work from the SDL owner.
 * RU: Ставить отрисовку стола и предпросмотр в очередь из потока SDL.
 */
#define PAIRED_SCENE_WORKERS 2U   /* A new independent scene can pass one obsolete scene. */
#define PAIRED_PREVIEW_WORKERS 1U /* The preview borrows one displayed scene. */


/* EN: Show ready pane work and bounded ink before timers, input dispatch and GC.
 * The owner excludes previews that borrow the desktop. On stale geometry leave
 * recovery to present_async. Return zero only on native presentation failure.
 * RU: Показать готовые панели и ограниченный участок мазка до таймеров, ввода
 * и GC. Владелец исключает другие предпросмотры. Устаревшую геометрию
 * восстановит present_async. Ноль означает ошибку нативного показа. */
static int present_input_damage(FVM_PairedView *view, FVM_Context *context, int *wait_ms)
{
    unsigned long scene, revision;
    if (!view->damage_count || view->camera_revision || view->drag_key || view->drag_pending ||
        fvm_model_texture_dirty(context, 0))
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

/* EN: Install workers on the owner-owned queue if absent. Notify the SDL owner
 * when work completes. Return zero if allocation or thread startup failed.
 * RU: Запустить заданное число потоков, если очередь ещё не создана.
 * Готовность будит владельца SDL. При ошибке запуска вернуть ноль. */
static int ensure_raster_queue(FVM_PairedView *view, FVM_RenderQueue **queue, unsigned workers)
{
    if (!*queue)
    {
        if (fvm_render_queue_create(workers, execute_raster, release_raster, queue) != FVM_OK)
        {
            return 0;
        }
        fvm_render_queue_notify(*queue, view->notify, view->notify_state);
    }
    return 1;
}


/* EN: An input-driven replacement scene can supersede an independent job.
 * The old job owns its recording and pixels; pane, ink and camera updates
 * may borrow or adopt the displayed recording and retain FIFO processing.
 * RU: Новый снимок после ввода может заменить независимое задание.
 * Старая работа владеет своими командами и пикселями. Обновления панели,
 * мазка и камеры используют показанный снимок и сохраняют порядок. */
static int replace_detached_scene(const FVM_PairedView *view, unsigned long scene)
{
    return view->stage_bound && view->painted_revision && view->raster_pending &&
        view->detached_scene && scene != view->detached_scene &&
        view->seen_input != view->detached_inputs && !view->damage_count &&
        !view->camera_revision && !view->camera_failed;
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
    if (!ensure_raster_queue(view, &view->raster_queue, PAIRED_SCENE_WORKERS) ||
        !ensure_raster_queue(view, &view->drag_queue, PAIRED_PREVIEW_WORKERS))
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
        if (view->raster_pending && view->detached_scene && priority_editor_pending(view))
        {
            /* The marked pane is checked against the displayed base before submission.
             * If admitted, the queue drops the obsolete independent scene. */
            (void)submit_damage(view, context, revision, scene);
        }
        if (replace_detached_scene(view, scene))
        {
            const unsigned long superseded = view->detached_scene;
            if (!submit_raster(view, context, root, revision, scene))
            {
                return 0;
            }
            if (view->trace_frames)
            {
                fprintf(stderr, "FVM_PAIRED_RASTER_REPLACED %lu %lu\n", superseded, scene);
            }
        }
        if (view->raster_pending && !take_raster(view, context, scene, revision, 0))
        {
            return 0;
        }
        if (yield_after_tab(view, wait_ms))
        {
            return 1;
        }
        if (!view->raster_pending)
        {
            /* EN: A pane patch cannot replace an independently composed pose.
             * RU: Частичная перерисовка окна не заменяет отдельный слой модели. */
            const int new_pose = fvm_model_texture_dirty(context, 0);
            damage = new_pose ? -1 : submit_damage(view, context, revision, scene);
            if (damage == 2)
            {
                *wait_ms = 0;
            }
            if (damage < 0 || (!damage && (revision != view->painted_revision ||
                (view->editor_recover_scene && scene != view->displayed_scene)) &&
                !submit_camera(view, context, root, revision, scene)))
            {
                if (damage < 0)
                {
                    /* A settled camera can already have acknowledged this revision. */
                    view->painted_revision = 0;
                }
                if (new_pose || view->camera_revision || view->camera_failed)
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
    if (!take_shelf_cards(view, context))
    {
        return 0;
    }
    if (shown != view->painted_revision)
    {
        *wait_ms = 0;
    }
    return 1;
}
