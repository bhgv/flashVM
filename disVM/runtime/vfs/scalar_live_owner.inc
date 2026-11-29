/* Copyright (c) 2026 bhgv
 * EN: Decode and reply to private live scalar work using the original wire frames.
 * RU: Принять живой скаляр и ответить по исходному формату протокола.
 */


/* EN: Decode a complete borrowed scalar call of the specified tag into result.
 * RU: Декодировать полную заимствованную запись заданного тега в result. */
static int decode_live_scalar(unsigned long tag, const void *bytes, size_t size, void *result)
{
    StyxScalarKind kind;
    return styxscalarread(tag, bytes, size, &kind, result) && kind == STYX_SCALAR_CALL;
}


/* EN: Wait on the frame's native inbox path with one scalar tag. Return (2, value)
 * with an armed scope, (0, 0) for EOF or (-1, 0) for rejected work.
 * RU: Ждать нативный приёмник path с одним тегом. Вернуть (2, value) с контекстом,
 * (0, 0) при EOF или (-1, 0) при отказе. */
void Vfsnative_scalarlivedispatchnext(void *frame)
{
    F_Vfsnative_scalarlivedispatchnext call;
    WORD result[2] = {-1, 0};
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Vfsnative_scalarlivedispatchnext, ret), sizeof(result));
    if (call.tag != STYX_FUNCTION_REQUEST_TAG && call.tag != STYX_FUNCTION_BIG_TAG)
    {
        error("invalid live scalar request tag");
    }
    int64_t value = 0;
    int ready = dvm_scalar_owner_next(call.path, (unsigned long)call.tag, decode_live_scalar, &value, 1);
    if (ready > 0)
    {
        DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)currun();
        if (owner && dvm_provider_is_local_scalar_call(owner->remote_call_context) && dvm_scalar_arm_handoff())
        {
            result[0] = 2;
            result[1] = value;
        }
        else
        {
            dvm_scalar_caller_end(currun());
        }
    }
    else
    {
        result[0] = ready;
    }
    dvm_sys_scalar_result(result, call.ret, sizeof(result));
}


/* EN: Complete the current worker's private reply with the frame's status and
 * value. Raise on a missing live scope or failed write. Consumes the reply scope.
 * RU: Ответить в отдельный приёмник с переданными статусом и значением. Вызвать
 * исключение без живого контекста или при сбое записи. Освободить контекст. */
void Vfsnative_scalarlivereply(void *frame)
{
    F_Vfsnative_scalarlivereply call;
    if (!frame || frame == H || (uintptr_t)frame > UINTPTR_MAX - sizeof(call))
    {
        error(exBounds);
    }
    DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)currun();
    if (!owner || !owner->remote_call_reply || !dvm_provider_is_local_scalar_call(owner->remote_call_context))
    {
        error("invalid live scalar reply scope");
    }
    memmove(&call, frame, sizeof(call));
    dvm_scalar_owner_reply(H, STYX_FUNCTION_REPLY_TAG, call.success, call.value, 1);
}
