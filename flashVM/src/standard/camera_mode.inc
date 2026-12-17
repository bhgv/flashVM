/* Copyright (c) 2026 bhgv
 * EN: Accept an AVM1 mode request without performing capture in a script callback.
 * RU: Принять запрос режима AVM1 без захвата устройства внутри сценария.
 */

#define FVM_CAMERA_DEFAULT_WIDTH 160U  /* Requested width when the argument is omitted. */
#define FVM_CAMERA_DEFAULT_HEIGHT 120U /* Requested height when the argument is omitted. */
#define FVM_CAMERA_MAX_REQUEST_FPS 240.0 /* Bound requested host frame cadence. */


/* [GC:] EN: Read the script's requested rate, or the AS2 default before any request.
 * RU: Прочитать запрошенную частоту кадров либо значение AS2 по умолчанию. */
FVM_Result requested_fps(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *,
    FVM_Value *out, void *)
{
    if (State *camera = state(context, self))
    {
        fvm_value_number(out, camera->mode.fps ? camera->mode.fps : FVM_CAMERA_DEFAULT_FPS);
    }
    return FVM_OK;
}


/* [GC:] EN: Queue a capture cursor preference without changing the desktop pointer.
 * RU: Сохранить параметр курсора в захвате, оставив указатель рабочего стола прежним. */
FVM_Result set_cursor(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *, void *)
{
    FVM_Value visible;
    fvm_value_boolean(&visible, 0);
    const FVM_Result result = count ? fvm_exec_to_boolean(context, args, &visible) : FVM_OK;
    if (result == FVM_OK)
    {
        if (State *camera = state(context, context->avm1_camera == self ? self : 0))
        {
            camera->cursor = visible.boolean;
            camera->cursor_pending = true;
        }
    }
    return result;
}


/* [GC:] EN: Read the optional AS2 arguments. Publish the entire request only
 * after all coercions succeed and self still denotes the current source.
 * RU: Прочитать необязательные аргументы AS2. Сохранить запрос после
 * успешного преобразования, пока self остаётся действующим источником. */
FVM_Result set_mode(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *, void *)
{
    if (self != context->avm1_camera || !state(context, self))
    {
        return FVM_OK;
    }
    double values[] = {FVM_CAMERA_DEFAULT_WIDTH, FVM_CAMERA_DEFAULT_HEIGHT, FVM_CAMERA_DEFAULT_FPS};
    for (unsigned int i = 0; i < sizeof(values) / sizeof(values[0]) && i < count; ++i)
    {
        if (args[i].type != FVM_VALUE_UNDEFINED)
        {
            FVM_Value converted;
            const FVM_Result result = fvm_exec_to_number(context, 0, args + i, &converted);
            if (result != FVM_OK)
            {
                return result;
            }
            values[i] = converted.number;
        }
    }
    FVM_Value favor;
    fvm_value_boolean(&favor, 1);
    if (count > sizeof(values) / sizeof(values[0]) && args[3].type != FVM_VALUE_UNDEFINED)
    {
        const FVM_Result result = fvm_exec_to_boolean(context, args + 3, &favor);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (!(values[0] >= 1 && values[0] <= FVM_VIDEO_MAX_EXTENT &&
          values[1] >= 1 && values[1] <= FVM_VIDEO_MAX_EXTENT &&
          values[2] >= 1 && values[2] <= FVM_CAMERA_MAX_REQUEST_FPS))
    {
        return FVM_OK;
    }
    if (State *camera = state(context, context->avm1_camera == self ? self : 0))
    {
        FVM_AVM1CameraMode mode = {sizeof(mode), static_cast<unsigned int>(values[0]),
            static_cast<unsigned int>(values[1]), values[2], favor.boolean != 0};
        camera->mode = mode;
        camera->mode_pending = true;
    }
    return FVM_OK;
}
