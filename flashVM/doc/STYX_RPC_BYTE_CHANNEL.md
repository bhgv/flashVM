# Paired RPC byte channel

[Русский](STYX_RPC_BYTE_CHANNEL.ru.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

Create a channel with `vfs.localChannel("a[y]", slots)` or get one from
a native RPC call. The Limbo signature is `chan of array of byte`.
In FlashVM call the channel's own `send` and `recv` methods.

```actionscript
var request = vfs.localChannel("a[y]", 1);
request.send([ref model.total], channel.NOWAIT);
var reply = proxy.relay(request);
var value = reply.recv();
```

Each wire element holds one [S-record](UNIBUS_SRECORD.md) of up to
8192 bytes. The default receive restores the type. The registry retains
live cells until the receiver opens its leases. The channel handles
copied values, cyclic graphs, exact exports and named cells.

Calling `close()` on the owner-local FlashVM channel releases leases held
by unread messages in that queue. A duplex result mailbox also releases
unread tickets when the last peer lease and operation fids retire.
A message already taken from either queue can still be unpacked by its
receiver.
[C mailbox callback](../../lib/styxrpc/reference/channel_mailbox_cleanup.md)

When `recv` returns an `SRecord` or `SRecordData` containing a live
reference, the inspection view retains the lease for that frame. Body and
nested views share it. The sender can replay those views after the
original sender has released its own handle. Collecting the last
related view schedules the lease to close.

In Limbo, import `RecordMessage` from the loaded Styxnamed instance.
Use `send(value [, mode])` and `recv([mode])` on the byte channel.
`recv()` returns the typed pick. `RawRecords` and `ByteRecords`
select the frame and body. Use [pack](../../disVM/runtime/styx-named-api/pack.md)
and [unpack](../../disVM/runtime/styx-named-api/unpack.md) for explicit
inspection and replay.

[send](STYX_RPC_BYTE_CHANNEL_SEND.md) · [recv](STYX_RPC_BYTE_CHANNEL_RECV.md) · [Paired example](../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
