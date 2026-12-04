/* Copyright (c) 2026 bhgv
 * EN: Route persistent RTMP commands and owner-thread transport notifications.
 * RU: Доставлять команды сессии RTMP и уведомления в потоке владельца.
 */
#ifndef FVM_RTMP_SESSION_HPP
#define FVM_RTMP_SESSION_HPP /* Private NetConnection transport routing. */

#include "net_stream.hpp"
#include "net_remoting.hpp"

namespace fvm_net
{


/* [GC:] EN: Queue an admitted endpoint on the installed host transport.
 * RU: Поставить допущенный адрес в очередь установленного транспорта. */
FVM_Result open_rtmp_session(FVM_Context *context, Connection &connection, const FVM_Value &endpoint);


/* [GC:] EN: Invalidate and cancel the session without calling ActionScript.
 * RU: Отменить сессию и её номер без вызова ActionScript. */
void close_rtmp_session(FVM_Context *context, Connection &connection);


/* [GC:] EN: Retire persistent transport work when the host changes the grant.
 * RU: Отменить постоянные соединения при смене допуска хоста. */
void revoke_rtmp_sessions(FVM_Context *context);


/* [GC:] EN: Queue a validated short name on stream's existing session.
 * RU: Поставить проверенное имя потока в очередь действующей сессии. */
FVM_Result open_rtmp_play(FVM_Context *context, FVM_NetStreamState &stream, const Connection &connection,
    const FVM_Value &name);


/* [GC:] EN: Retire a play ticket without closing the application.
 * RU: Завершить поток без отключения приложения. */
void close_rtmp_play(FVM_NetStreamState &stream);
}
#endif
