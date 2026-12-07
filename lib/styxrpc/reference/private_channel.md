# Private UniBus channels

[Русский](private_channel.ru.md) · [Named channels](named_channel.md) · [C declarations](../include/styxrpc/named_srecord.h)

A private channel uses the standard S-record FIFO of the attached Styx channel
service. It gets an opaque capability and has no path in the ordinary VFS.
Participants can run in one process or on different connections to the same
registry. Each owns an open fid. Closing the last fid destroys the queue and
releases its retained frames. A received reference with its own lease survives.

## C API

Include `styxrpc/named_srecord.h` and link `StyxRpc::launch`.

- `styxrpc_channel_private_until(session, capacity, join, token, out, stop, state)`
  creates a queue with a null `join`. Capacity counts frames. Zero allows the
  queue to grow as memory permits. Otherwise, `join` supplies exactly
  `STYXRPC_CHANNEL_TOKEN` bytes and capacity is ignored. Success writes the
  token and transfers one owned fid to `out`. Keep a participant open until
  the recipient joins. The recipient can send and receive on that fid.
- `styxrpc_channel_try_send` accepts a complete S-record and sets `accepted`
  after a confirmed attempt. Zero means the buffer was full.
  `styxrpc_channel_try_recv` returns a malloc-owned frame and byte count or
  `NULL` and zero for an empty queue. Both calls wait for a Styx reply.
- `styxrpc_channel_private_state` returns the queued frame, waiting sender and
  waiting receiver counts, in that order. `styxrpc_channel_private_capacity`
  changes capacity without discarding queued frames.

Use the ordinary [send](named_send_until.md) and [recv](named_recv_until.md) calls to wait
for space or a frame. Serialize operations on each fid. The optional stop
callback borrows its state for the call. A rejected request, cancellation or
disconnect returns a non-success status. Close a failed fid before joining
again. The caller releases returned frames with `free` and fids with
`styxrpc_vfs_close`. A record can use the full UniBus `L` limit of 16 MiB.
Consecutive `Twrite` and `Tread` operations use the negotiated Styx message
size. Standalone cell values keep their 65,536-byte limit.

## Wire profile

Requests use the existing five-byte header on the service fid. All counters
below are big-endian UInt32. Reply bodies keep the standard four-byte length
prefix. Write-only controls are confirmed by the owning Styx write.

| Opcode | Request body | Reply |
| --- | --- | --- |
| 17 | Capacity | 24-byte token |
| 18 | Complete token | Write confirmation |
| 19 | Empty | S-record or empty body |
| 20 | Complete S-record | Empty on admission, one zero byte if full |
| 21 | Empty | Three counts in C API order |
| 22 | New capacity | Write confirmation |
| 23 | Empty | Confirmed retirement |

Opcode 23 retires a Limbo enrollment before its file object is collected.
It is available as of 0.2015. Ordinary `Tclunk` also closes the fid. The
provider validates admission against its live registry. The token expires
when the last participant leaves.

[Two real FlashVM processes](../../../flashVM/doc/STYX_RPC_PEER_CHANNELS.md#run-acceptance) · [SDK FIFO and retirement check](../tests/named_peer_private.inc) · [ActionScript and Limbo example](../tests/flashvm/PRIVATE_CHANNEL.md)
