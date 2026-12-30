/* Copyright (c) 2026 bhgv
 * EN: Exchange copied Watch requests without waiting on the debugger's caller.
 * RU: Обмениваться копиями запросов Watch без ожидания у вызывающего отладчик.
 */
#ifndef FVM_DEBUG_WATCH_MAILBOX_HPP
#define FVM_DEBUG_WATCH_MAILBOX_HPP

#include "debug_snapshot.h"
#include "../../ports/channel_sync.h"

enum FVM_WatchExchange
{
    FVM_WATCH_REFUSED, /* Invalid, busy with a different request, or refused by the guest. */
    FVM_WATCH_PENDING, /* Submitted or in progress on the VM thread. */
    FVM_WATCH_READY    /* A matching reply was copied to the caller. */
};


/* EN: With sync held, submit query or collect its exact reply into out.
 * RU: Под замком sync отправить query либо скопировать точный ответ в out. */
FVM_WatchExchange fvm_debug_watch_exchange(FVM_DebugWatchMailbox &mail, FVM_PortSync *sync,
    const FVM_DebugWatchQuery &query, FVM_DebugWatchPage &out);


struct FVM_DebugTasks;

/* EN: Poll the selected stopped worker in tasks, copying only the requested page.
 * RU: Опросить выбранный поток в tasks, копируя только запрошенную страницу. */
FVM_WatchExchange fvm_debug_tasks_poll_watch(FVM_DebugTasks *tasks, const FVM_DebugWatchQuery &query,
    FVM_DebugWatchPage &out);


/* EN: With sync held, copy a pending page from the stopped VM. Release sync
 * across VM reads and reacquire it before replying. Called only by the VM owner.
 * RU: Под замком sync забрать запрос остановленной VM. Снять замок на время
 * чтения и снова захватить перед ответом. Вызывает только владелец VM. */
void fvm_debug_watch_answer(FVM_Context *context, FVM_DebugWatchIndex &index,
    FVM_DebugWatchMailbox &mail, FVM_PortSync *sync);

#endif
