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
Different fids can operate in separate OS threads. Pending waits poll in bounded
requests without holding the transport lock between polls. A broken session
ends the wait. Close the endpoint on a failed operation.

Providers can link `StyxRpc::serve` and use `styxrpc_named_registry` with
optional namespace claim, visibility and release hooks. For each control fid
allocate `styxrpc_named_endpoint`, dispatch offsets through
`styxrpc_named_submit` and `styxrpc_named_reply`, and call
`styxrpc_named_retire` on clunk or connection loss. The registry pairs
the oldest compatible waiters and owns any accepted frames in a buffered port. Destroy the registry
after its final endpoint. Callbacks must keep state alive and must not reenter
the registry.

The reserved `/.channels` service accepts requests over an ordinary read/write
fid. Write the operation byte followed by a four-byte big-endian body length
and the body. Operation 1 enrolls an absolute VFS path, 2 posts a read and 3 posts
a write. Each operation begins at offset zero. For read and write, poll the
reply at offset zero. A zero-byte read means pending. Replies start with a
four-byte big-endian payload size. A size of zero acknowledges a matched or queued write.
A read reply carries the writer's frame. Fragments are transferred at consecutive
offsets. Each value carries a mandatory type byte. The header defines the
scalar, snapshot and issuer-descriptor tags.
[Paired module references](module_refs.md) use tag 9 with the scope
advertised by the pair on its named-service stream or reverse DisVM mount.

DisVM ships [Styxnamed](../../../disVM/module/styxnamed.m). Load
`styxnamed.dis`, call `init()`, and `open("/jobs")` in the paired namespace.
The raw methods accept tagged byte arrays. The [typed Limbo API](../../../disVM/runtime/STYX-NAMED-VALUES.md)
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

[`styxrpc_named_open_buffered_until`](named_open_buffered_until.md) uses
operation 10 instead of 1. Its body is one unsigned capacity byte in
1–8 followed by the canonical absolute path without a NUL terminator.
The extent includes the capacity byte. Operation 1 selects capacity zero.
An existing path requires the original capacity. Successful enrollment
is confirmed by the successful final write.

Both modes use the same read and write operations and the same frame
tags. A full queue makes further writes wait. The next read takes the
oldest buffered frame and moves the oldest waiting writer into the freed
slot before a later writer can enter. Readers wait in arrival order.
Clunk removes an unaccepted waiting operation. An already accepted
frame stays available to the remaining participants. The final clunk
discards all unread frames and releases their registry cell leases.

The queue owns the bytes and cell pins together. A read moves the pins
to the reading fid until its next operation or close. Attach any needed
cells before that point. The existing module-reference descriptors keep
their issuer-specific lifetime. [FlashVM, Limbo and C SDK example](../tests/flashvm/NAMED_BUFFER.md)

## Mixed Array wire frame

Tag `10` is followed by one byte containing the field count from 1 to 64.
Each field has a four-byte big-endian length including its own tag, followed
by an ordinary scalar, FVMG snapshot or [tag `8` with a cell token and optional path](named_cell.md).
The complete message fits in 65,536 bytes. Nested vectors and other
descriptor tags are refused. Invalid lengths, trailing bytes and stale
tokens reject the whole send.

The registry pins every cell through a pending send or buffered frame
and transfers those pins to the reading fid. The pins live until that fid's next operation or close.
Attach the wanted cells on independent fids before the next channel call.
A failed pin releases every pin acquired from that frame and refuses the
send. Cancellation uses the same uncertain-outcome rules as a regular send.

[C vector read](named_vector_read.md) · [C vector write](named_vector_write.md) ·
[AS and Limbo](../../../flashVM/doc/STYX_RPC_NAMED_VECTOR.md)

## Structured graph with live slots

Tag 11 precedes a one-byte slot count from 1 to 64. Next come a complete
tag-1 FVMG snapshot and, for each slot, a selector and exact descriptor.
Place a UInt32BE byte count before each snapshot, selector and
descriptor. The complete message fits in 65,536 bytes.

| Record | Contents |
| --- | --- |
| Snapshot | A complete FVMG envelope with its length and CRC-32. The source sets each reference destination to `undefined`. |
| Selector | A tag-8 record with an all-zero token and a nonempty typed key path. Numeric and text keys address different hybrid entries. |
| Descriptor | A tag-8 cell or [tag-9 exact module export](module_refs.md). |

The registry validates the framing and pins tag-8 cells through the
next operation of the reader fid or its close. The receiver checks
tag-9 scope and that each selector addresses an existing placeholder.
The publisher keeps tag-9 exports live through use. A stale cell
rejects the entire write and releases the pins acquired for that frame.
Attach wanted tag-8 cells before the next `recv`.

[Decode](named_structured_read.md) · [Encode](named_structured_write.md) · [Paired example](../tests/flashvm/NAMED_FIELDS.md)
