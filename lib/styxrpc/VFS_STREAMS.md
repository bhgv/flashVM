# Pollable Styx VFS streams

[Русский](VFS_STREAMS.ru.md) · [SDK README](README.md) · [VFS control](VFS_CONTROL.md)

Use a pollable stream when a playback tick must continue while a remote file
opens or replies to a read. The hosted C launch SDK runs each admitted stream
on a native worker against a mounted multiplexed or sequential Styx session. The polling
thread owns the stream handle. The worker keeps the exact opened fid, holds
its own client reference, and never stores a pointer to a caller's output
buffer. Each stream has one pending read and at most one buffered reply.

## Read and cancel

1. Call [`styxrpc_vfs_stream_open`](reference/vfs_stream_open.md) with a relative
   path and an encoded file size budget. The worker walks, opens and stats the
   file through the ordinary VFS visibility checks.
2. On eligible ticks, call [`styxrpc_vfs_stream_poll_size`](reference/vfs_stream_poll_size.md)
   until it returns `STYXRPC_STREAM_OK`. The count describes the remote file's
   bytes at open time.
3. Call [`styxrpc_vfs_stream_read`](reference/vfs_stream_read.md) at the number
   of bytes already delivered. While pending, keep that offset and poll again
   on a later tick. The worker reads through the lower of the remaining
   extent, the supplied buffer size and the fid's effective I/O unit.
4. Call [`styxrpc_vfs_stream_close`](reference/vfs_stream_close.md) on completion,
   cancellation or error. Close consumes the handle immediately. On a multiplexed
   session the worker flushes a pending RPC and clunks its fid. On a sequential
   session it lets the active RPC finish under the transport deadline, discards
   the reply and clunks its fid. Other RPCs on that sequential session still
   follow wire order.

The worker confirms EOF with a separate read after the last chunk. An early
EOF or unexpected trailing byte fails the stream. The worker quota counts
detached cancellations through cleanup and allows 128 concurrent workers
per process. Allocation and worker admission failures return
`STYXRPC_STREAM_NO_MEMORY`.

The standalone hosted `styxrpc-vfs-stream-wire` test holds open, stat, data
and EOF replies on both transports. It verifies a second read and `Tflush`
on the multiplexed session, and prompt admission and cancellation while a
sequential read is pending. Both paths check `Tclunk`, short chunks and malformed
file lengths. [Wire test](tests/vfs_stream_wire.c)
