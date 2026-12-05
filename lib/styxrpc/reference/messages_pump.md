# styxrpc_messages_pump

[Русский](messages_pump.ru.md) · [Header](../include/styxrpc/messages.h) · [Implementation](../src/message_client.c)

Include `styxrpc/messages.h` and link `StyxRpc::launch`.

```c
StyxRpcStatus styxrpc_messages_pump(StyxRpcMessagePort *port);
```

Pass a live client `port` on its owner thread outside callbacks using the
same session. In synchronous mode the pump sends queued bytes and issues one
ordinary Styx read for up to the open fid's effective data limit. It consumes
the actual reply count immediately and retains incomplete S-records for later
reads. In evented mode it dispatches the bytes already copied by the native
reader. Callbacks run on the owner after record validation. They can queue
output for the next transfer.

`STYXRPC_OK` means at least one user message was delivered. `STYXRPC_MORE`
means none was ready, even if the call moved bytes. `STYXRPC_INVALID` on
I/O, framing or receiver error retires the port. Earlier callbacks may
already have run. The caller still owns the port and must close it.
Passing a server port, NULL or calling recursively on the port also
returns `STYXRPC_INVALID`. The SDK does not replay writes with uncertain
outcome.

[Custom message setup](custom_messages.md) · [Evented mode](messages_evented.md) · [Socket example](../tests/message_socket.c)
