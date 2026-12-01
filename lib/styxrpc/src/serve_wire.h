/* Copyright (c) 2026 bhgv
 * EN: Private access for a service that defers reads on its own Styx server.
 * RU: Доступ службы к своему серверу Styx для отложенных чтений.
 */
#ifndef STYXRPC_SERVE_WIRE_H
#define STYXRPC_SERVE_WIRE_H
#include "styxrpc/serve.h"

struct Styxserver;


/* EN: Borrow server's wire dispatcher on its owning thread through destroy.
 * RU: Заимствовать диспетчер server в его потоке до уничтожения сервера. */
struct Styxserver *styxrpc_server_wire(StyxRpcServer *server);

#endif
