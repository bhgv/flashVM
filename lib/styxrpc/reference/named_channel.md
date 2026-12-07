# Named StyxRPC channels

[Русский](named_channel.ru.md) · [C declarations](../include/styxrpc/named_channel.h) · [Client](../src/named_channel_client.c) · [Registry](../src/named_channel.c) · [FlashVM](../../../flashVM/doc/STYX_RPC_NAMED_CHANNEL.md)

Link the hosted `StyxRpc::launch` target and use an already attached client.
`styxrpc_named_open(session, path)` returns one owned, read/write fid or NULL.
Pass a canonical absolute VFS path with fewer than 1024 bytes including the
leading slash. Release the fid with `styxrpc_vfs_close`.
`styxrpc_named_recv` takes the oldest buffered frame or waits for a writer and
transfers a malloc-owned frame. `styxrpc_named_send` borrows a nonempty frame
until a matching reader or a free slot accepts it.
Both return a `StyxRpcIoOutcome`. Serialize operations on each individual fid.
Different fids can operate in separate OS threads. A pending operation keeps
one read outstanding on the multiplexed session, leaving other fids available.
The read waits for a slot, a peer, cancellation or disconnect. A caller-supplied
C stop predicate is still sampled on its caller's thread. Close the endpoint on
a failed operation.

Connections that lack a long-lived read slot issue one ordinary read under the
transport's deadline. A peer can complete it on an independent connection.

Providers can link `StyxRpc::serve` and use `styxrpc_named_registry` with
optional namespace claim, visibility and release hooks. For each control fid
allocate `styxrpc_named_endpoint`, dispatch offsets through
`styxrpc_named_submit` and `styxrpc_named_reply`. When the registry reports a
pending reply, park the read until the attached native wake is notified. Call
`styxrpc_named_retire` on clunk or connection loss. The registry pairs
the oldest compatible waiters and owns any accepted frames in a buffered port. Destroy the registry
after its final endpoint. Callbacks must keep state alive and must not reenter
the registry.

The reserved `/.channels` service accepts requests over an ordinary read/write
fid. Write the operation byte followed by a four-byte big-endian body length
and the body. Operation 11 enrolls a named port, 2 posts a recv and
3 posts a send. Each operation begins at offset zero. Issue a four-byte read at
offset zero for the acknowledgement. Its reply is deferred while pending. A
`Tflush`, clunk or disconnect withdraws an operation that is still unmatched.
An already paired or queued transfer remains committed. Replies start with a
four-byte big-endian payload size. A size of zero acknowledges a matched or queued write.
A read reply carries the writer's complete S-record. Fragments use consecutive
offsets. The S-record tag identifies its schema.
[Paired module references](module_refs.md) use tag 9 with the scope
advertised by the pair on its named-service stream or reverse DisVM mount.

DisVM ships [Styxnamed](../../../disVM/module/styxnamed.m). Load
`styxnamed.dis`, call `init()`, and `open("/jobs")` in the paired namespace.
The byte methods accept complete checked S-records. The [typed Limbo API](../../../disVM/runtime/STYX-NAMED-VALUES.md)
adds direct value exchange, live cell leases and a portable graph view.
See the compiled [Limbo](../tests/flashvm/named_pair.b) and
[ActionScript](../tests/flashvm/named_pair.as) acceptance sources.

[Shared cells](named_cell.md) use the same service.
The [hosted peer service](named_peer_host.md) publishes this protocol on a
delegated stream and a local client mount served by independent workers.
The [module slot registry](module_slot_named_registry.md) reserves names
against a live callback tree.

Use [cancellable receive](named_recv_until.md) and [cancellable send](named_send_until.md) for a local stop hook.

Use [cancellable enrollment](named_open_until.md) to stop during service setup or the registration write.

## Buffered enrollment

The body of operation 11 is one unsigned capacity byte from 0 to 8, then
the canonical absolute path without a NUL terminator. The extent includes
the capacity byte. Zero selects rendezvous. Participants of the same name
use the same capacity. The confirmed final write acknowledges enrollment.
[`styxrpc_named_open_srecord_until`](named_open_srecord_until.md) accepts the
whole range. [`styxrpc_named_open_buffered_until`](named_open_buffered_until.md)
accepts positive capacities.

Both modes use the same read and write operations and the same frame
tags. A full queue makes further writes wait. The next read takes the
oldest buffered frame and moves the oldest waiting writer into the freed
slot before a later writer can enter. Readers wait in arrival order.
Clunk removes an unaccepted waiting operation. An already accepted
frame stays available to the remaining participants. The final clunk
discards all unread frames and releases their registry cell leases.

The queue owns the bytes and cell pins together. A read moves the pins
to the reading fid until its next operation or close. While it holds them,
attach a cell directly or [hold the entire record](named_hold_record_until.md)
on a separate fid for inspection and replay.
[FlashVM, Limbo and C SDK example](../tests/flashvm/NAMED_BUFFER.md)

## Nested values

A vector is tag 14 with 1–64 complete field records in order. A structure is
tag 15 with one complete FVMG graph record (tag 1) and 1–64 pairs of complete
path and reference records. A path uses tag 16 and carries typed keys. A
reference uses tag 8 for a [registry cell](named_cell.md) or tag 9 for an
[exact module export](module_refs.md). The outer record obeys the UniBus `L` limit of 16 MiB. Each child has its own length and checksums.

Use the counted vector and structure helpers for decoded payloads. The
unified codec translates those payloads to complete child records when
constructing a wire container. The registry checks each child, rejects stale
cells and releases pins acquired by a failed write. Module references use the
issuer's scope and lifetime.

[Vector codec](named_vector_read.md) · [Structure codec](named_structured_read.md) · [S-record layouts](../../../flashVM/doc/UNIBUS_SRECORD.md#nested-typed-containers)
