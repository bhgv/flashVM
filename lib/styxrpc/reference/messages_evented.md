# styxrpc_messages_evented

[Русский](messages_evented.ru.md) · [Header](../include/styxrpc/messages.h)

```c
StyxRpcStatus styxrpc_messages_evented(StyxRpcMessagePort *port,
    void (*notify)(void *), void *state);
```

Enable event-driven I/O on an open client message port with a native
multiplexer. Link `StyxRpc::launch`. Enable it once from the port owner.
One native thread holds a deferred Styx read at the open fid's effective
data limit and a second sends queued batches. A short reply publishes its
actual count immediately. The read uses bit 62 of the byte offset to request a deferred reply.
The remaining bits identify the next byte on the same fid. The server
completes the read when bytes are available and retires it on flush or clunk.

`notify` must signal readiness without waiting. Keep its `state` alive
through port close. The port owner calls `styxrpc_messages_pump` on that
signal to deliver copied data to receive callbacks. Sending copies the
next batch into the native writer's slot when it is free. `STYXRPC_OK`
indicates startup succeeded. `STYXRPC_INVALID` leaves the original port
without workers. Close cancels and joins the workers before freeing the fid.
