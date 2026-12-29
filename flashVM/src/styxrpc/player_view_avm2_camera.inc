/* Copyright (c) 2026 bhgv
 * EN: Adapt stage input to the paired desktop's revision and camera protocol.
 * RU: Согласовать ввод сцены с протоколом ревизий и камеры парного рабочего стола.
 */


/* EN: Reserve a new revision for this stage. Zero denotes the unversioned player.
 * RU: Выдать номер кадра сцены. Ноль оставлен для плеера без ревизий. */
static void stage_revision(FVM_PairedView *view, FVM_Value *revision)
{
    if (view->stage_revision == PAIRED_FRAME_REVISION_MAX)
    {
        view->stage_revision = 0;
    }
    fvm_value_number(revision, ++view->stage_revision);
}


/* EN: Tag the moving subtree and fixed outline before recording the first ordinary frame.
 * RU: Пометить подвижное поддерево и рамку до записи первого обычного кадра. */
static FVM_Result bind_stage_camera(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_PairedView *view = state;
    (void)receiver;
    if (count != 2 || args[0].type != FVM_VALUE_OBJECT || args[1].type != FVM_VALUE_OBJECT ||
        args[0].object == args[1].object)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (input_number(c, args[0].object, "_dragRasterKey", FVM_DESKTOP_RASTER_WINDOWS) != FVM_OK ||
        input_number(c, args[1].object, "_dragRasterKey", FVM_DESKTOP_RASTER_INDICATOR) != FVM_OK)
    {
        return FVM_ERROR;
    }
    /* EN: A replacement scene supersedes an unfinished translation.
     * RU: Новая сцена отменяет незавершённое перемещение прежней. */
    if (view->camera_revision)
    {
        view->camera_settling = 1;
    }
    view->stage_bound = 1;
    fvm_desktop_window_stage_wheel_axes(view->window, 1);
    view->stage_rebound = 1;
    view->painted = 0;
    fvm_value_boolean(out, 1);
    return FVM_OK;
}


/* EN: Record complete top-level pane bounds. Group children share their owner's tile.
 * RU: Записать границы корневых окон. Дочерние вкладки входят в плитку группы. */
static FVM_Result mark_stage_pane(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)receiver;
    (void)state;
    if (count != 4 || args[0].type != FVM_VALUE_OBJECT || !valid_frame_revision(args + 1) ||
        args[1].number < 1 || args[1].number > FVM_DESKTOP_RASTER_MAX_KEY ||
        !valid_frame_revision(args + 2) || args[2].number > PAIRED_MAX_PIXELS ||
        !valid_frame_revision(args + 3) || args[3].number > PAIRED_MAX_PIXELS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fvm_object_set(c, args->object, "_dragRasterKey", args + 1) != FVM_OK ||
        fvm_object_set(c, args->object, "_dragRasterWidth", args + 2) != FVM_OK ||
        fvm_object_set(c, args->object, "_dragRasterHeight", args + 3) != FVM_OK ||
        input_number(c, args->object, "_dragRasterHeader", 24) != FVM_OK)
    {
        return FVM_ERROR;
    }
    fvm_value_boolean(out, 1);
    return FVM_OK;
}


/* EN: Cache the authored pane's local pointer bounds independently of its raster tile.
 * RU: Сохранить локальные границы ввода окна независимо от его плитки. */
static FVM_Result set_stage_pointer_bounds(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_Result result;
    (void)receiver;
    (void)state;
    if (count != 5 || args[0].type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_avm2_set_pointer_bounds(c, args[0].object, args[1].type == FVM_VALUE_NULL ? NULL : args + 1);
    if (result == FVM_OK)
    {
        fvm_value_boolean(out, 1);
    }
    return result;
}


/* EN: Forward a translation or release to the same owner queue used by hostInput.
 * RU: Передать сдвиг или отпускание в общую с hostInput очередь владельца. */
static FVM_Result move_stage_camera(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_PairedView *view = state;
    FVM_Value host, words[4];
    (void)receiver;
    if (!view->stage_bound || !input_revision(c, "frameRevision") ||
        fvm_get_global(c, "hostInput", &host) != FVM_OK || host.type != FVM_VALUE_OBJECT)
    {
        fvm_value_boolean(out, 0);
        return FVM_OK;
    }
    view->stage_motion = 1;
    /* EN: Null outline means a clamped step. No worker job or new revision.
     * RU: Пустая рамка означает упор в границу. Не выдавать работу и ревизию. */
    if (count == 3 && args[2].type == FVM_VALUE_NULL)
    {
        fvm_value_boolean(out, 1);
        return FVM_OK;
    }
    stage_revision(view, words);
    if (!count)
    {
        return finish_camera(c, host.object, 1, words, out, state);
    }
    if (count != 3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memcpy(words + 1, args, 3 * sizeof(*args));
    return publish_camera(c, host.object, 4, words, out, state);
}


/* EN: Reuse the paired pane-damage and stamp queue from the AVM2 display owner.
 * The first segment requests the presentation revision as its stroke ID.
 * RU: Ставить отрезок в общую очередь повреждений панели у владельца AVM2.
 * Первый отрезок получает номер презентации как идентификатор мазка. */
static FVM_Result grow_stage_ink(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_PairedView *view = state;
    FVM_Value host, words[6], key, stroke, result;
    FVM_Result status;
    (void)receiver;
    if (count != 3 || args[0].type != FVM_VALUE_OBJECT || args[1].type != FVM_VALUE_OBJECT ||
        (args[2].type != FVM_VALUE_NULL && args[2].type != FVM_VALUE_OBJECT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_number(out, 0);
    if (!view->stage_bound || !input_revision(c, "frameRevision") ||
        fvm_get_global(c, "hostInput", &host) != FVM_OK || host.type != FVM_VALUE_OBJECT ||
        fvm_object_get(c, args[0].object, "_dragRasterKey", &key) != FVM_OK ||
        !valid_frame_revision(&key) || key.number < 1 || key.number > PAIRED_FRAME_PANE_MAX)
    {
        return FVM_OK;
    }
    stage_revision(view, words);
    fvm_value_boolean(words + 1, 1);
    words[2] = key;
    words[3] = args[0];
    words[4] = args[1];
    stroke = words[0];
    if (args[2].type == FVM_VALUE_OBJECT)
    {
        words[5] = args[2];
        if (fvm_object_get(c, args[2].object, "0", &stroke) != FVM_OK || !valid_frame_revision(&stroke))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!stroke.number)
        {
            stroke = words[0];
            if (fvm_object_set(c, args[2].object, "0", &stroke) != FVM_OK)
            {
                return FVM_ERROR;
            }
        }
    }
    status = publish_frame(c, host.object, args[2].type == FVM_VALUE_OBJECT ? 6 : 5, words, &result, view);
    if (status == FVM_OK)
    {
        view->stage_motion = 1;
        *out = stroke;
    }
    return status;
}


/* EN: Queue the latest pixels for a pane already in the displayed scene.
 * A pending full frame can finish first. Its updated tile bounds will be
 * checked when the queue is drained. Layout changes supersede the refresh.
 * RU: Поставить в очередь новое содержимое окна из показанной сцены.
 * Начатый полный кадр может завершиться первым. Границы его плиток
 * будут проверены при чтении очереди. Смена раскладки заменяет обновление. */
static FVM_Result queue_stage_pane(FVM_Context *c, const FVM_Value *clip,
    FVM_Value *out, FVM_PairedView *view, enum PairedPaneUpdate mode, const int *edges)
{
    const int settled = mode != PAIRED_PANE_PREVIEW;
    const int priority = mode == PAIRED_PANE_TAB || mode == PAIRED_PANE_VIEWPORT;
    enum PairedPaneUpdate editor_input = priority ? mode : PAIRED_PANE_PREVIEW;
    FVM_Value host, revision, key;
    int same_editor;
    fvm_value_boolean(out, 0);
    if (!view->stage_bound || !view->painted || view->stage_rebound || view->drag_key || view->camera_revision ||
        view->stage_revision == PAIRED_FRAME_REVISION_MAX ||
        (!priority && input_revision(c, "sceneRevision") != view->displayed_scene) ||
        fvm_get_global(c, "hostInput", &host) != FVM_OK || host.type != FVM_VALUE_OBJECT ||
        fvm_object_get(c, clip->object, "_dragRasterKey", &key) != FVM_OK ||
        !valid_frame_revision(&key) || key.number < 1 || key.number > PAIRED_FRAME_PANE_MAX)
    {
        return FVM_OK;
    }
    same_editor = view->damage_count == 1 && view->damage[0].settled_editor &&
        view->damage[0].key == (unsigned)key.number;
    if (!priority && same_editor)
    {
        editor_input = view->damage[0].editor_input;
    }
    if (settled && (view->stage_movie_preview || view->drag_pending || view->camera_failed ||
        (editor_input == PAIRED_PANE_PREVIEW && view->seen_input != view->presented_inputs) ||
        (!same_editor && (view->damage_count || (view->raster_pending && (!priority || !view->detached_scene)) ||
            (!priority && input_revision(c, "frameRevision") != view->painted_revision)))))
    {
        return FVM_OK;
    }
    stage_revision(view, &revision);
    if (!queue_damage(view, c, host.object, (unsigned long)revision.number, (unsigned)key.number, clip, !settled, edges))
    {
        return FVM_OK;
    }
    view->stage_motion = 1;
    if (settled)
    {
        view->damage[0].settled_editor = 1;
        view->damage[0].editor_input = editor_input;
    }
    fvm_value_boolean(out, 1);
    return input_number(c, host.object, "frameRevision", revision.number);
}


/* EN: A bare pane uses the progressive preview path. A settled editor request
 * also requires the current desktop outside that pane to be on screen.
 * RU: Сам клип обновляется по правилам предпросмотра. Запрос от редактора
 * дополнительно требует, чтобы остальная часть рабочего стола уже была показана. */
static FVM_Result repaint_stage_pane(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_Value editor;
    (void)receiver;
    if (count != 1 || args[0].type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fvm_object_get(c, args[0].object, "settledEditor", &editor) == FVM_OK && editor.type == FVM_VALUE_OBJECT)
    {
        return queue_stage_pane(c, &editor, out, state, PAIRED_PANE_EDITOR, NULL);
    }
    if (fvm_object_get(c, args[0].object, "tabEditor", &editor) == FVM_OK && editor.type == FVM_VALUE_OBJECT)
    {
        return queue_stage_pane(c, &editor, out, state, PAIRED_PANE_TAB, NULL);
    }
    if (fvm_object_get(c, args[0].object, "shelfCards", &editor) == FVM_OK && editor.type == FVM_VALUE_OBJECT)
    {
        fvm_value_boolean(out, submit_shelf_cards(state, c, editor.object));
        return FVM_OK;
    }
    if (fvm_object_get(c, args[0].object, "tabPending", &editor) == FVM_OK && editor.type == FVM_VALUE_BOOLEAN &&
        editor.boolean)
    {
        FVM_PairedView *view = state;
        fvm_value_boolean(out, priority_editor_pending(view) && view->damage[0].editor_input == PAIRED_PANE_TAB &&
            view->painted_revision < view->damage[0].serial);
        return FVM_OK;
    }
    if (fvm_object_get(c, args[0].object, "tabPointer", &editor) == FVM_OK && editor.type == FVM_VALUE_BOOLEAN &&
        editor.boolean)
    {
        FVM_PairedView *view = state;
        const int quiet = view->stage_bound && view->painted && !view->stage_movie_preview && !view->stage_rebound;
        if (quiet)
        {
            view->stage_motion = 1;
        }
        fvm_value_boolean(out, quiet);
        return FVM_OK;
    }
    if (fvm_object_get(c, args[0].object, "sourceViewport", &editor) == FVM_OK && editor.type == FVM_VALUE_OBJECT)
    {
        int edges[4];
        FVM_Value bounds;
        if (fvm_object_get(c, args[0].object, "bounds", &bounds) != FVM_OK || bounds.type != FVM_VALUE_OBJECT ||
            !frame_edges(c, bounds.object, edges))
        {
            return FVM_INVALID_ARGUMENT;
        }
        return queue_stage_pane(c, &editor, out, state, PAIRED_PANE_VIEWPORT, edges);
    }
    if (fvm_object_get(c, args[0].object, "sourceWheel", &editor) == FVM_OK && editor.type == FVM_VALUE_BOOLEAN &&
        editor.boolean)
    {
        FVM_PairedView *view = state;
        double horizontal, vertical;
        FVM_Result result = FVM_OK;
        const size_t samples = fvm_desktop_window_source_wheel(view->window, &horizontal, &vertical);
        fvm_value_boolean(out, samples != 0);
        if (samples)
        {
            result = input_number(c, args[0].object, "horizontal", horizontal);
            if (result == FVM_OK)
            {
                result = input_number(c, args[0].object, "vertical", vertical);
            }
            /* EN/RU: A quiet burst covers only its own inputs / тихая серия покрывает только свой ввод. */
            if (result == FVM_OK && view->seen_input - view->presented_inputs == samples &&
                input_revision(c, "frameRevision") == view->painted_revision &&
                input_revision(c, "sceneRevision") == view->displayed_scene)
            {
                view->stage_motion = 1;
                view->presented_inputs = view->seen_input;
            }
        }
        return result;
    }
    return queue_stage_pane(c, args, out, state, PAIRED_PANE_PREVIEW, NULL);
}


/* EN: Apply a translation or size change to the pane's retained raster layers.
 * RU: Применить смещение или изменение размера к сохранённым слоям окна. */
static FVM_Result preview_stage_pane(FVM_Context *c, unsigned count, const FVM_Value *args,
    FVM_Value *out, FVM_PairedView *view, int resize)
{
    FVM_Value start[6];
    FVM_Result result;
    if (!count && !resize)
    {
        cancel_drag(view, 1);
        view->painted = 0;
        fvm_value_boolean(out, 1);
        return FVM_OK;
    }
    fvm_value_boolean(out, 0);
    if (!view->stage_bound || count != (resize ? 5u : 6u) || !valid_frame_revision(args) ||
        args[0].number < 1 || args[0].number > FVM_DESKTOP_RASTER_MAX_KEY ||
        args[3].type != FVM_VALUE_NUMBER || args[4].type != FVM_VALUE_NUMBER ||
        (!resize && args[5].type != FVM_VALUE_BOOLEAN))
    {
        return FVM_OK;
    }
    if (!view->drag_key)
    {
        memcpy(start, args, 3 * sizeof(*start));
        fvm_value_number(start + 3, 0);
        fvm_value_number(start + 4, 0);
        fvm_value_number(start + 5, 0);
        result = begin_pane_drag(c, 6, start, out, view, resize);
        if (result != FVM_OK || !out->boolean)
        {
            return result;
        }
    }
    if (view->drag_key == (unsigned)args[0].number && view->drag_resize == resize &&
        fvm_movie_drag_preview_translation(view->displayed_recording, view->drag_key,
            args[3].number, args[4].number, &view->drag_dx, &view->drag_dy))
    {
        view->drag_hidden = !resize && args[5].boolean;
        view->stage_motion = 1;
        fvm_value_boolean(out, 1);
    }
    return FVM_OK;
}


static FVM_Result preview_stage_drag(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)receiver;
    return preview_stage_pane(c, count, args, out, state, 0);
}

static FVM_Result preview_stage_resize(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)receiver;
    return preview_stage_pane(c, count, args, out, state, 1);
}


/* EN: Set whether an ordinary Movie Preview is running. The AVM2 display owner passes one boolean.
 * RU: Установить режим обычного предпросмотра ролика. Владелец сцены AVM2 передаёт один флаг. */
static FVM_Result set_stage_movie_preview(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_PairedView *view = state;
    (void)c;
    (void)receiver;
    if (count != 1 || args[0].type != FVM_VALUE_BOOLEAN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    view->stage_movie_preview = args[0].boolean;
    fvm_value_boolean(out, 1);
    return FVM_OK;
}


/* EN: During movie testing, advance only the frame revision for redraws of the same layout.
 * This keeps completed animation frames eligible for presentation during pointer motion.
 * RU: При тестировании ролика перерисовка прежней раскладки меняет лишь ревизию кадра,
 * чтобы готовые кадры анимации можно было показать во время движения указателя. */
static int stage_publication(FVM_PairedView *view, FVM_Context *c, int input)
{
    FVM_Value host, fields[2], result;
    int changed = !view->painted || (input && !view->stage_motion);
    view->stage_motion = 0;
    if (!view->stage_bound || !changed || view->drag_key)
    {
        return 1;
    }
    stage_revision(view, fields);
    fvm_value_boolean(fields + 1, view->stage_movie_preview && !view->stage_rebound);
    view->painted = 1;
    view->stage_rebound = 0;
    return fvm_get_global(c, "hostInput", &host) == FVM_OK && host.type == FVM_VALUE_OBJECT &&
        publish_frame(c, host.object, 2, fields, &result, view) == FVM_OK;
}


/* EN: Publish stage chrome above damage from the same native motion batch.
 * RU: Показать элементы сцены поверх изменений того же пакета движений. */
static FVM_Result invalidate_desktop_overlay(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_PairedView *view = state;
    (void)c;
    (void)receiver;
    (void)args;
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    view->painted = 0;
    fvm_value_boolean(out, 1);
    return FVM_OK;
}


/* EN: Publish a full frame whose listed pane roots remained unchanged on the AS owner.
 * Any unlisted subtree follows ordinary capture, including all fixed chrome.
 * RU: Опубликовать полный кадр с неизменившимися в AS указанными корнями.
 * Остальные поддеревья и неподвижные слои записываются штатно. */
static FVM_Result repaint_retained_panes(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_PairedView *view = state;
    FVM_Value host, size, fields[2], accepted;
    unsigned keys[PAIRED_DAMAGE_LIMIT], i, key_count = 0;
    int displayed_inputs;
    FVM_Result status;
    (void)receiver;
    fvm_value_boolean(out, 0);
    if (count != 1 || args[0].type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!view->stage_bound || view->stage_movie_preview ||
        view->drag_key || view->drag_pending || view->damage_count || view->camera_revision ||
        !view->displayed_recording || !view->painted_revision ||
        fvm_get_global(c, "hostInput", &host) != FVM_OK || host.type != FVM_VALUE_OBJECT ||
        fvm_object_get(c, args[0].object, "length", &size) != FVM_OK || !valid_frame_revision(&size) ||
        size.number < 1 || size.number > PAIRED_DAMAGE_LIMIT)
    {
        return FVM_OK;
    }
    displayed_inputs = view->painted && !view->stage_rebound && !view->raster_pending &&
        view->seen_input == view->presented_inputs &&
        input_revision(c, "frameRevision") == view->painted_revision &&
        input_revision(c, "sceneRevision") == view->displayed_scene;
    for (i = 0; i < (unsigned)size.number; ++i)
    {
        char name[16];
        FVM_Value clip, key;
        snprintf(name, sizeof(name), "%u", i);
        if (fvm_object_get(c, args[0].object, name, &clip) != FVM_OK || clip.type != FVM_VALUE_OBJECT ||
            fvm_object_get(c, clip.object, "_dragRasterKey", &key) != FVM_OK || !valid_frame_revision(&key) ||
            key.number < 1 || key.number > PAIRED_FRAME_PANE_MAX)
        {
            return FVM_OK;
        }
        /* EN: The fixed list has its own visual revision. Other panes depend on the displayed input state.
         * RU: У списка собственная ревизия отрисовки. Остальные окна зависят от показанного состояния ввода. */
        if (displayed_inputs || key.number == FVM_DESKTOP_RASTER_PROJECT_ROWS)
        {
            keys[key_count++] = (unsigned)key.number;
        }
    }
    if (!key_count)
    {
        return FVM_OK;
    }
    stage_revision(view, fields);
    fvm_value_boolean(fields + 1, 0);
    status = publish_frame(c, host.object, 2, fields, &accepted, view);
    if (status == FVM_OK)
    {
        memcpy(view->retained_keys, keys, key_count * sizeof(*keys));
        view->retained_count = key_count;
        view->retained_revision = (unsigned long)fields[0].number;
        view->retained_input = view->seen_input;
        view->painted = 1;
        view->stage_rebound = 0;
        view->stage_motion = 1;
        fvm_value_boolean(out, 1);
    }
    return status;
}


/* EN: Stamp the marked project result list with the current owner-side visual revision.
 * RU: Записать текущую ревизию отрисовки отмеченного списка результатов проекта. */
static FVM_Result stamp_project_rows(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_Value key;
    FVM_Result status;
    (void)receiver;
    (void)state;
    fvm_value_boolean(out, 0);
    if (count != 2 || args[0].type != FVM_VALUE_OBJECT || !valid_frame_revision(args + 1) ||
        args[1].number < 1 ||
        fvm_object_get(c, args[0].object, "_dragRasterKey", &key) != FVM_OK ||
        key.type != FVM_VALUE_NUMBER || key.number != FVM_DESKTOP_RASTER_PROJECT_ROWS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = fvm_object_set(c, args[0].object, "_projectRowsRevision", args + 1);
    fvm_value_boolean(out, status == FVM_OK);
    return status;
}


/* EN: Expose the paired camera only with the detached raster worker.
 * RU: Открыть парную камеру только при наличии отдельного потока растеризации. */
static FVM_Result install_stage_camera(FVM_Context *c, FVM_Object *port, FVM_PairedView *view)
{
    if (fvm_object_define_method_rooted(c, port, "markCameraPane", mark_stage_pane, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "setPointerBounds", set_stage_pointer_bounds, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "bindCamera", bind_stage_camera, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "publishCamera", move_stage_camera, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "setMoviePreviewFrames", set_stage_movie_preview, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "growInk", grow_stage_ink, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "invalidateDesktopOverlay", invalidate_desktop_overlay, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "repaintCameraPane", repaint_stage_pane, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "repaintRetainedPanes", repaint_retained_panes, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "stampProjectRows", stamp_project_rows, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "previewPaneDrag", preview_stage_drag, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "previewPaneResize", preview_stage_resize, view, NULL) != FVM_OK)
    {
        return FVM_ERROR;
    }
    return fvm_object_define_method_rooted(c, port, "finishCamera", move_stage_camera, view, NULL);
}
