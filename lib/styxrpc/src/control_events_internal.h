/* Copyright (c) 2027 bhgv
 * EN: Deferred event reads for the native control-tree dispatcher.
 * RU: Отложенные чтения событий нативного дерева управления.
 */
#ifndef STYXRPC_CONTROL_EVENTS_INTERNAL_H
#define STYXRPC_CONTROL_EVENTS_INTERNAL_H
#include "styxrpc/control.h"

/* EN: Borrow an open control cookie on the wire owner, consuming one event
 * byte or retaining this read until publication/flush. Return a Styx error.
 * RU: Заимствовать fid у владельца, выдать байт или удержать чтение до
 * публикации/flush. Вернуть ошибку Styx. */
char *styxrpc_control_events_read(Styxserver *, void *, uint64_t, char *, ulong *);


/* EN: Complete ready event reads on the dispatcher only.
 * RU: Завершить готовые чтения только у диспетчера. */
void styxrpc_control_events_resume(StyxRpcControl *);
#endif
