# styxrpc_named_recv_until

[Русский](named_recv_until.ru.md) · [Named channels](named_channel.md) · [Header](../include/styxrpc/named_channel.h)

Receive a named-channel frame with cancellation.

Include `styxrpc/named_channel.h`. Pass an open channel fid `file`
from `styxrpc_named_open` or [`styxrpc_named_open_buffered_until`](named_open_buffered_until.md). On success, `bytes` owns the received buffer for `free` and `size` is its byte count. Both outputs stay unchanged on failure.

The optional `stop(state)` hook runs on the calling thread before
submission and while a multiplexed data reply is pending. Return nonzero
to request cancellation. The callback must finish promptly and must
leave the operation fid alone. A NULL hook gives the normal blocking wait.

On `STYXRPC_IO_CANCELLED`, close the fid with `styxrpc_vfs_close`.
A submitted read may already have consumed a frame, so avoid a blind retry.
A multiplexed session flushes a transmitted request by tag. The peer
must acknowledge the flush within the session deadline. Concurrent calls
on other fids can progress while the session stays healthy. Serialize
operations on the same fid.
