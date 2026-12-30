/* Copyright (c) 2026 bhgv
 * [GC:] EN: Pump one copied notification into a live AVM2 dispatcher.
 * RU: Доставить одну копию уведомления живому диспетчеру AVM2.
 */
#include "fre_context_private.hpp"
#include "../avm2/fre_status.hpp"


/* [GC:] EN: Validate target before popping the FIFO of context. Never touch
 * the context again after entering the dispatcher. User listeners can
 * dispose their extension or post another event. No retry on listener error.
 * RU: Проверить target до чтения очереди context. После входа в диспетчер
 * не обращаться к context. Слушатель может завершить свой контекст или
 * поставить новое событие. Не повторять доставку при ошибке слушателя. */
extern "C" FVM_Result fvm_fre_context_dispatch_status(FVM_FREContext *context, FVM_Object *target)
{
    if (!fvm_fre_status_ready(context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Context *owner = context->extension->owner;
    if (!fvm_fre_status_target(owner, target))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FREStatus event;
    const FVM_Result status = fvm_fre_context_poll_status(context, &event);
    if (status != FVM_OK)
    {
        return status;
    }
    return fvm_fre_deliver_status(owner, target, event.code, event.level);
}
