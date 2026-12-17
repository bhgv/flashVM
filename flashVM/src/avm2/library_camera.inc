/* Copyright (c) 2026 bhgv
 * EN: Bind Player 9 publication controls to the host's granted camera.
 * RU: Связать параметры публикации Player 9 с выданной хостом камерой.
 */


/* [GC:] EN: Read a capture setting by name from camera, leaving unrelated members to the prototype.
 * RU: Прочитать параметр camera по имени, оставляя прочие свойства прототипу. */
FVM_Result read_capture(FVM_Object &camera, const FVM_Value &name, FVM_Value &out)
{
    const fvm_camera::State *source = fvm_camera::state(camera.owner, &camera);
    if (!source)
    {
        return FVM_NOT_FOUND;
    }
    if (core_name(name, "bandwidth"))
    {
        out = number(source->bandwidth);
    }
    else if (core_name(name, "quality"))
    {
        out = number(source->quality);
    }
    else if (core_name(name, "keyFrameInterval"))
    {
        out = number(source->interval);
    }
    else if (core_name(name, "loopback"))
    {
        fvm_value_boolean(&out, source->loopback);
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}


/* [GC:] EN: Convert the validated argument list before editing a still-granted camera.
 * Return void for these methods and leave the previous pair intact on invalid input.
 * RU: Преобразовать аргументы до изменения действующей камеры. Вернуть void,
 * сохранив прежнюю пару параметров при неверных значениях. */
FVM_Result configure_capture(FVM_Object &camera, const FVM_Value &name, size_t count,
                             const FVM_Value *args, FVM_Value &out)
{
    const bool loop = core_name(name, "setLoopback");
    const bool cursor = core_name(name, "setCursor");
    const bool quality = core_name(name, "setQuality");
    if (!loop && !cursor && !quality && !core_name(name, "setKeyFrameInterval"))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Value values[2] = {};
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result result = coerce(camera.owner, values[i], loop || cursor ? BooleanType : IntType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_value_undefined(&out);
    fvm_camera::State *source = fvm_camera::state(camera.owner, &camera);
    if (!source || camera.owner->avm1_camera != &camera)
    {
        return FVM_OK;
    }
    if (loop)
    {
        source->loopback = count && values[0].boolean;
    }
    else if (cursor)
    {
        source->cursor = values[0].boolean;
        source->cursor_pending = true;
    }
    else if (quality)
    {
        if (values[0].number >= 0 && values[1].number >= 0 && values[1].number <= FVM_CAMERA_MAX_QUALITY)
        {
            source->bandwidth = static_cast<int>(values[0].number);
            source->quality = static_cast<int>(values[1].number);
        }
    }
    else if (values[0].number >= 1 && values[0].number <= FVM_CAMERA_MAX_INTERVAL)
    {
        source->interval = static_cast<int>(values[0].number);
    }
    return FVM_OK;
}
