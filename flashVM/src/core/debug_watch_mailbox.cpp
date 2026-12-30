/* Copyright (c) 2026 bhgv
 * EN: Exchange one stop-bound Watch page through a native mailbox.
 * RU: Обмениваться одной страницей Watch конкретной остановки через нативную очередь.
 */
#include "debug_watch_mailbox.hpp"


/* EN/RU: See debug_watch_mailbox.hpp. / См. debug_watch_mailbox.hpp. */
FVM_WatchExchange fvm_debug_watch_exchange(FVM_DebugWatchMailbox &mail, FVM_PortSync *sync,
    const FVM_DebugWatchQuery &query, FVM_DebugWatchPage &out)
{
    const bool same = mail.query.task == query.task && mail.query.stop == query.stop &&
        mail.query.object == query.object && mail.query.cursor == query.cursor;
    if (mail.pending)
    {
        return same ? FVM_WATCH_PENDING : FVM_WATCH_REFUSED;
    }
    if (same)
    {
        mail.query.stop = 0;
        if (mail.accepted)
        {
            out = mail.page;
            return FVM_WATCH_READY;
        }
        return FVM_WATCH_REFUSED;
    }
    mail.query = query;
    mail.pending = 1;
    mail.accepted = 0;
    fvm_port_sync_signal_all(sync);
    return FVM_WATCH_PENDING;
}


/* EN/RU: See debug_watch_mailbox.hpp. / См. debug_watch_mailbox.hpp. */
void fvm_debug_watch_answer(FVM_Context *context, FVM_DebugWatchIndex &index,
    FVM_DebugWatchMailbox &mail, FVM_PortSync *sync)
{
    const FVM_DebugWatchQuery query = mail.query;
    FVM_DebugWatchPage page;
    fvm_port_sync_unlock(sync);
    const int accepted = fvm_debug_watch_page(context, &index, &query, &page);
    fvm_port_sync_lock(sync);
    if (accepted)
    {
        mail.page = page;
    }
    mail.accepted = accepted;
    mail.pending = 0;
    fvm_port_sync_signal_all(sync);
}
