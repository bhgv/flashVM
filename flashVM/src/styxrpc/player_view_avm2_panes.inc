/* Copyright (c) 2027 bhgv
 * EN: Typed, synchronous pane requests. Only detached raster work runs on a worker.
 * RU: Типизированные синхронные запросы панелей. В рабочий поток уходит отделённая растеризация.
 */


/* EN: Return status and the Boolean decision or void tag as one small value.
 * RU: Вернуть статус и логическое решение либо признак void одним малым значением. */
static FVM_PaneReply pane_reply(FVM_Result status, int accepted)
{
    FVM_PaneReply reply;
    reply.status = status;
    reply.accepted = accepted;
    return reply;
}


/* EN: Queue the latest pixels for a pane already in the displayed scene.
 * A pending full frame can finish first. Its updated tile bounds will be
 * checked when the queue is drained. Layout changes supersede the refresh.
 * RU: Поставить в очередь новое содержимое окна из показанной сцены.
 * Начатый полный кадр может завершиться первым. Границы его плиток
 * будут проверены при чтении очереди. Смена раскладки заменяет обновление. */
static FVM_PaneReply queue_stage_pane(FVM_Context *c, const FVM_Value *clip,
    FVM_PairedView *view, enum PairedPaneUpdate mode, const int *edges)
{
    const int settled = mode != PAIRED_PANE_PREVIEW;
    const int priority = mode == PAIRED_PANE_TAB || mode == PAIRED_PANE_VIEWPORT;
    enum PairedPaneUpdate editor_input = priority ? mode : PAIRED_PANE_PREVIEW;
    FVM_Value host, revision, key;
    int same_editor;
    if (!view->stage_bound || !view->painted || view->stage_rebound || view->drag_key || view->camera_revision ||
        view->stage_revision == PAIRED_FRAME_REVISION_MAX ||
        (!priority && input_revision(c, "sceneRevision") != view->displayed_scene) ||
        fvm_get_global(c, "hostInput", &host) != FVM_OK || host.type != FVM_VALUE_OBJECT ||
        fvm_object_get(c, clip->object, "_dragRasterKey", &key) != FVM_OK ||
        !valid_frame_revision(&key) || key.number < 1 || key.number > PAIRED_FRAME_PANE_MAX)
    {
        return pane_reply(FVM_OK, 0);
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
        return pane_reply(FVM_OK, 0);
    }
    stage_revision(view, &revision);
    if (!queue_damage(view, c, host.object, (unsigned long)revision.number, (unsigned)key.number, clip, !settled, edges))
    {
        return pane_reply(FVM_OK, 0);
    }
    view->stage_motion = 1;
    if (settled)
    {
        view->damage[0].settled_editor = 1;
        view->damage[0].editor_input = editor_input;
    }
    return pane_reply(input_number(c, host.object, "frameRevision", revision.number), 1);
}


/* EN: A bare pane uses the progressive preview path. A settled editor request
 * also requires the current desktop outside that pane to be on screen.
 * RU: Сам клип обновляется по правилам предпросмотра. Запрос от редактора
 * дополнительно требует, чтобы остальная часть рабочего стола уже была показана. */
static FVM_PaneReply repaint_stage_pane(FVM_Context *c, void *state, FVM_Object *request,
    double revision, FVM_Object *metadata)
{
    FVM_Value editor;
    FVM_PairedView *view = state;
    (void)revision;
    (void)metadata;
    if (fvm_object_get(c, request, "settledEditor", &editor) == FVM_OK && editor.type == FVM_VALUE_OBJECT)
    {
        return queue_stage_pane(c, &editor, view, PAIRED_PANE_EDITOR, NULL);
    }
    if (fvm_object_get(c, request, "tabEditor", &editor) == FVM_OK && editor.type == FVM_VALUE_OBJECT)
    {
        return queue_stage_pane(c, &editor, view, PAIRED_PANE_TAB, NULL);
    }
    if (fvm_object_get(c, request, "shelfCards", &editor) == FVM_OK && editor.type == FVM_VALUE_OBJECT)
    {
        return pane_reply(FVM_OK, submit_shelf_cards(view, c, editor.object));
    }
    if (fvm_object_get(c, request, "tabPending", &editor) == FVM_OK && editor.type == FVM_VALUE_BOOLEAN &&
        editor.boolean)
    {
        return pane_reply(FVM_OK, priority_editor_pending(view) && view->damage[0].editor_input == PAIRED_PANE_TAB &&
            view->painted_revision < view->damage[0].serial);
    }
    /* EN: Acknowledge a bounded scroll before secondary editor changes can
     * widen its damage. A clipped patch may remain queued after presentation.
     * RU: Показать прокрутку до расширения области вторичными изменениями.
     * Частично видимая область может оставаться в очереди после показа. */
    if (fvm_object_get(c, request, "viewportPending", &editor) == FVM_OK &&
        editor.type == FVM_VALUE_BOOLEAN && editor.boolean)
    {
        return pane_reply(FVM_OK, priority_editor_pending(view) && view->damage[0].bounded &&
            view->damage[0].editor_input == PAIRED_PANE_VIEWPORT &&
            view->painted_revision < view->damage[0].serial && view->damage[0].painted != view->damage[0].serial);
    }
    if (fvm_object_get(c, request, "tabPointer", &editor) == FVM_OK && editor.type == FVM_VALUE_BOOLEAN &&
        editor.boolean)
    {
        const int quiet = view->stage_bound && view->painted && !view->stage_movie_preview && !view->stage_rebound;
        if (quiet)
        {
            view->stage_motion = 1;
        }
        return pane_reply(FVM_OK, quiet);
    }
    if (fvm_object_get(c, request, "sourceViewport", &editor) == FVM_OK && editor.type == FVM_VALUE_OBJECT)
    {
        int edges[4];
        FVM_Value bounds;
        if (fvm_object_get(c, request, "bounds", &bounds) != FVM_OK || bounds.type != FVM_VALUE_OBJECT ||
            !frame_edges(c, bounds.object, edges))
        {
            return pane_reply(FVM_INVALID_ARGUMENT, 0);
        }
        return queue_stage_pane(c, &editor, view, PAIRED_PANE_VIEWPORT, edges);
    }
    if (fvm_object_get(c, request, "sourceWheel", &editor) == FVM_OK && editor.type == FVM_VALUE_BOOLEAN &&
        editor.boolean)
    {
        double horizontal, vertical;
        FVM_Result result = FVM_OK;
        const size_t samples = fvm_desktop_window_source_wheel(view->window, &horizontal, &vertical);
        if (samples)
        {
            result = input_number(c, request, "horizontal", horizontal);
            if (result == FVM_OK)
            {
                result = input_number(c, request, "vertical", vertical);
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
        return pane_reply(result, samples != 0);
    }
    /* [GC:] EN: The queue stores a managed clip, not the borrowed request pointer.
     * RU: В очереди сохраняется управляемый клип без заимствованного адреса запроса. */
    fvm_value_undefined(&editor);
    editor.type = FVM_VALUE_OBJECT;
    editor.object = request;
    return queue_stage_pane(c, &editor, view, PAIRED_PANE_PREVIEW, NULL);
}


/* EN: Publish a full frame whose listed pane roots remained unchanged on the AS owner.
 * Any unlisted subtree follows ordinary capture, including all fixed chrome.
 * RU: Опубликовать полный кадр с неизменившимися в AS указанными корнями.
 * Остальные поддеревья и неподвижные слои записываются штатно. */
static FVM_PaneReply repaint_retained_panes(FVM_Context *c, void *state, FVM_Object *list,
    double revision, FVM_Object *metadata)
{
    FVM_PairedView *view = state;
    FVM_Value host, size, fields[2], accepted;
    unsigned keys[PAIRED_DAMAGE_LIMIT], i, key_count = 0;
    int displayed_inputs;
    FVM_Result status;
    (void)revision;
    (void)metadata;
    if (!view->stage_bound || view->stage_movie_preview ||
        view->drag_key || view->drag_pending || view->damage_count || view->camera_revision ||
        !view->displayed_recording || !view->painted_revision ||
        fvm_get_global(c, "hostInput", &host) != FVM_OK || host.type != FVM_VALUE_OBJECT ||
        fvm_object_get(c, list, "length", &size) != FVM_OK || !valid_frame_revision(&size) ||
        size.number < 1 || size.number > PAIRED_DAMAGE_LIMIT)
    {
        return pane_reply(FVM_OK, 0);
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
        if (fvm_object_get(c, list, name, &clip) != FVM_OK || clip.type != FVM_VALUE_OBJECT ||
            fvm_object_get(c, clip.object, "_dragRasterKey", &key) != FVM_OK || !valid_frame_revision(&key) ||
            key.number < 1 || key.number > PAIRED_FRAME_PANE_MAX)
        {
            return pane_reply(FVM_OK, 0);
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
        return pane_reply(FVM_OK, 0);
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
    }
    return pane_reply(status, status == FVM_OK);
}


/* EN: Commit a validated project revision to a pane with the project raster key.
 * RU: Опубликовать проверенную ревизию панели со специальным ключом списка проекта. */
static FVM_PaneReply stamp_project_rows(FVM_Context *c, void *state, FVM_Object *rows,
    double revision, FVM_Object *metadata)
{
    FVM_Value key, value;
    FVM_Result status;
    (void)state;
    if (!valid_revision_number(revision) || revision < 1 ||
        fvm_object_get(c, rows, "_dragRasterKey", &key) != FVM_OK ||
        key.type != FVM_VALUE_NUMBER || key.number != FVM_DESKTOP_RASTER_PROJECT_ROWS)
    {
        return pane_reply(FVM_INVALID_ARGUMENT, 0);
    }
    fvm_value_number(&value, revision);
    value.metatable = metadata;
    status = fvm_object_set(c, rows, "_projectRowsRevision", &value);
    return pane_reply(status, status == FVM_OK);
}


/* EN: Publish a complete gutter revision. Zero withdraws certification.
 * RU: Опубликовать готовую ревизию колонки. Ноль отзывает подтверждение. */
static FVM_PaneReply stamp_source_gutter(FVM_Context *c, void *state, FVM_Object *gutter,
    double revision, FVM_Object *metadata)
{
    FVM_Result status;
    (void)state;
    (void)metadata;
    status = valid_revision_number(revision) ?
        fvm_movieclip_stamp_source_gutter(c, gutter, (unsigned long)revision) : FVM_INVALID_ARGUMENT;
    return pane_reply(status, FVM_PANE_VOID);
}


/* EN: Bind an operation to its view-owned slot. Both dispatchers resolve
 * the current terminal method, including a later replacement.
 * RU: Связать операцию со слотом вида. Оба диспетчера проверяют текущий
 * метод терминала при каждом вызове, включая замену метода. */
static FVM_Result install_pane_method(FVM_Context *c, FVM_Object *port, const char *name,
    FVM_PaneBinding *binding, FVM_PairedView *view, FVM_PaneOperation operation, unsigned int arity)
{
    binding->view = view;
    binding->operation = operation;
    binding->arity = arity;
    return fvm_object_define_method_rooted(c, port, name, fvm_avm2_pane_adapter, binding, NULL);
}
