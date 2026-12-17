/* Copyright (c) 2026 bhgv
 * EN: Expose the owner's motion detector through the native Camera prototype.
 * RU: Предоставить детектор движения владельца через нативный прототип Camera.
 */

#define FVM_CAMERA_MAX_MOTION_TIMEOUT 2147483647.0 /* Largest script-visible timeout in milliseconds. */


/* EN: Read the selected numeric control from the active or retained camera.
 * RU: Прочитать числовой параметр действующей или удерживаемой камеры. */
template <typename Number, Number State::*member>
FVM_Result motion_property(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *,
                           FVM_Value *out, void *)
{
    if (const State *camera = state(context, self))
    {
        fvm_value_number(out, camera->*member);
    }
    return FVM_OK;
}


/* EN: Coerce both arguments before mutating a still-live camera's motion controls.
 * RU: Преобразовать оба аргумента до изменения параметров действующей камеры. */
FVM_Result set_motion(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
                      FVM_Value *, void *)
{
    if (!count || self != context->avm1_camera)
    {
        return FVM_OK;
    }
    FVM_Value level, timeout = number(FVM_CAMERA_MOTION_TIMEOUT);
    FVM_Result result = fvm_exec_to_number(context, 0, args, &level);
    if (result == FVM_OK && count > 1 && args[1].type != FVM_VALUE_UNDEFINED)
    {
        result = fvm_exec_to_number(context, 0, args + 1, &timeout);
    }
    if (result == FVM_OK && level.number >= 0 && level.number <= FVM_CAMERA_MOTION_MAX &&
        timeout.number >= 0 && timeout.number <= FVM_CAMERA_MAX_MOTION_TIMEOUT)
    {
        if (State *camera = state(context, self == context->avm1_camera ? self : 0))
        {
            camera->motion_level = static_cast<int>(level.number);
            camera->motion_timeout = static_cast<int>(timeout.number);
        }
    }
    return result;
}
