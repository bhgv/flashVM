/* Copyright (c) 2026 bhgv
 * [GC:] EN: Pump one copied notification into a live AVM2 dispatcher.
 * RU: Доставить одну копию уведомления живому диспетчеру AVM2.
 */
#include "fre_context_private.hpp"
#include "../core/runtime.hpp"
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



/* EN: Move the successful source and its skipped prefix to the end of
 * the owner list before reentry. A deleted current node needs no cursor.
 * RU: Перенести выбранный источник с пропущенным префиксом в конец списка
 * до входа в скрипт. Удаление текущего узла не оставляет курсор. */
template<class Node>
static void rotate_sources(Node *&head, Node *source, Node *Node::*next)
{
    Node *following = source->*next;
    if (following)
    {
        Node *tail = following;
        while (tail->*next)
        {
            tail = tail->*next;
        }
        tail->*next = head;
        head = following;
        source->*next = 0;
    }
}


/* [GC:] EN/RU: See avm2/fre_status.hpp. / См. avm2/fre_status.hpp. */
FVM_Result fvm_fre_air_pump(FVM_Context *owner)
{
    if (!owner || owner->native_module_busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (FVM_FREExtension *ext = owner->fre_extensions; ext; ext = ext->published_next)
    {
        for (FVM_FREContext *item = ext->guests; item; item = item->guest_next)
        {
            if (!fvm_fre_status_target(owner, item->proxy))
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_FREStatus event;
            const FVM_Result status = fvm_fre_context_poll_status(item, &event);
            if (status == FVM_NOT_FOUND)
            {
                continue;
            }
            if (status != FVM_OK)
            {
                return status;
            }
            /* [GC:] EN: No registry lock, iteration or host record access
             * after script entry. A thrown event has already been consumed.
             * RU: После входа в скрипт нет блокировки, обхода и доступа к
             * записям хоста. Событие уже удалено даже при исключении. */
            rotate_sources(ext->guests, item, &FVM_FREContext::guest_next);
            rotate_sources(owner->fre_extensions, ext, &FVM_FREExtension::published_next);
            return fvm_fre_deliver_status(owner, item->proxy, event.code, event.level);
        }
    }
    return FVM_OK;
}
