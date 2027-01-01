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


#include "player_view_avm2_bounds.inc"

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


#include "player_view_avm2_panes.inc"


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


/* EN: Expose the paired camera only with the detached raster worker.
 * RU: Открыть парную камеру только при наличии отдельного потока растеризации. */
static FVM_Result install_stage_camera(FVM_Context *c, FVM_Object *port, FVM_PairedView *view)
{
    if (fvm_object_define_method_rooted(c, port, "markCameraPane", mark_stage_pane, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "markCachedCameraPane", mark_cached_stage_pane, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "setPointerBounds", set_stage_pointer_bounds, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "bindCamera", bind_stage_camera, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "publishCamera", move_stage_camera, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "setMoviePreviewFrames", set_stage_movie_preview, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "growInk", grow_stage_ink, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "invalidateDesktopOverlay", invalidate_desktop_overlay, view, NULL) != FVM_OK ||
        install_pane_method(c, port, "repaintCameraPane", &view->repaint, view,
                            repaint_stage_pane, FVM_PANE_OBJECT_ARGS) != FVM_OK ||
        install_pane_method(c, port, "repaintRetainedPanes", &view->retained, view,
                            repaint_retained_panes, FVM_PANE_OBJECT_ARGS) != FVM_OK ||
        install_pane_method(c, port, "stampProjectRows", &view->project_stamp, view,
                            stamp_project_rows, FVM_PANE_REVISION_ARGS) != FVM_OK ||
        install_pane_method(c, port, "stampSourceGutter", &view->gutter_stamp, view,
                            stamp_source_gutter, FVM_PANE_REVISION_ARGS) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "previewPaneDrag", preview_stage_drag, view, NULL) != FVM_OK ||
        fvm_object_define_method_rooted(c, port, "previewPaneResize", preview_stage_resize, view, NULL) != FVM_OK)
    {
        return FVM_ERROR;
    }
    return fvm_object_define_method_rooted(c, port, "finishCamera", move_stage_camera, view, NULL);
}
