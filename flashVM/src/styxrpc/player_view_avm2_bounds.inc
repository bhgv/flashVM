/* Copyright (c) 2026 bhgv
 * EN: Bind the paired view and mark pane raster and pointer geometry on its owner.
 * RU: Привязать парный вид и отметить геометрию отрисовки и ввода у владельца.
 */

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
static FVM_Result mark_stage_bounds(FVM_Context *c, unsigned count, const FVM_Value *args,
    FVM_Value *out, int cache_pixels)
{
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
        input_number(c, args->object, "_dragRasterHeader", 24) != FVM_OK ||
        input_number(c, args->object, "_retainPanePixels", cache_pixels) != FVM_OK)
    {
        return FVM_ERROR;
    }
    fvm_value_boolean(out, 1);
    return FVM_OK;
}


/* EN: Mark ordinary pane geometry on the owner. / RU: Отметить обычную геометрию окна у владельца. */
static FVM_Result mark_stage_pane(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)receiver;
    (void)state;
    return mark_stage_bounds(c, count, args, out, 0);
}


/* EN: Mark geometry and request retention of exact detached pane bitmaps.
 * RU: Отметить геометрию и запросить сохранение точных независимых битмапов окна. */
static FVM_Result mark_cached_stage_pane(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)receiver;
    (void)state;
    return mark_stage_bounds(c, count, args, out, 1);
}


/* EN: Read only complete gutter revisions during capture. Zero withdraws certification.
 * RU: При записи читать только завершённые ревизии колонки. Ноль отзывает подтверждение. */
static FVM_Result stamp_source_gutter(FVM_Context *c, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)receiver;
    (void)state;
    fvm_value_undefined(out);
    if (count != 2 || args[0].type != FVM_VALUE_OBJECT || !valid_frame_revision(args + 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_movieclip_stamp_source_gutter(c, args[0].object, (unsigned long)args[1].number);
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
