# styxrpc_channel_mailbox_cleanup

[Русский](channel_mailbox_cleanup.ru.md) · [Declaration](../include/styxrpc/channel_mailbox.h) · [Implementation](../src/channel_mailbox.c) · [Byte channels](../../../flashVM/doc/STYX_RPC_BYTE_CHANNEL.md)

```c
#include <styxrpc/channel_mailbox.h>
int styxrpc_channel_mailbox_cleanup(StyxRpcChannelMailbox *mailbox,
    void (*discard)(void *state, const void *bytes, size_t size),
    void (*finish)(void *state), void *state);
```

Link `StyxRpc::rpc`. Install both callbacks on an active mailbox before
publishing it. Success returns 1 and transfers `state` to the mailbox.
A missing argument, a retired mailbox or another installed cleanup
returns 0 and leaves ownership with the caller.

When the resource retires after its operation fids close, `discard`
receives every unread incoming element in FIFO order and then every
unread outgoing element. The buffer is borrowed during that callback.
`finish` receives `state` once, even for an empty queue. Copy any bytes
needed afterward and release `state` in `finish`. Callbacks run outside the
mailbox mutex on the resource retirement thread. Schedule blocking work
on a separate worker.

[Runnable retirement test](../tests/channel_mailbox.c)
