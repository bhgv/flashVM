# vfs.refChannel

[Русский](STYX_RPC_REF_CHANNEL.ru.md)

[Paired references](../../disVM/runtime/STYX-MODULE-REFS.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
var refs = vfs.refChannel(carrier);
```

Wrap an open typed StyxRPC channel for transferring exact published module
references. `carrier` must take `array of byte` on the paired session. A local
channel can be created with `vfs.localChannel("a[y]", slots)`. A remote channel
can come from an RPC method result declared as `chan of array of byte`.

Construction performs no wire I/O. It returns an Object with
[send](STYX_RPC_REF_CHANNEL_SEND.md) and [recv](STYX_RPC_REF_CHANNEL_RECV.md).
The wrapper retains the underlying channel object. Operate on the context
owner and close the original carrier with its `close()`. Missing paired
scope, wrong element shape, wrong argument count or a closed channel rejects
construction. If the carrier closes after construction, later access follows
the carrier's error contract.

For a typed method argument, pass the original `carrier` to the native method
and use the wrapper at the AS boundaries. It puts a complete tag-9 reference
descriptor in each byte-array message. The original publisher keeps the export
live until all readers finish, including while a frame sits in a buffer.
A generic named cell lives in its named service. Use a named channel for
those leases and mixed graphs.

```actionscript
var carrier = vfs.localChannel("a[y]", 1);
var refs = vfs.refChannel(carrier);
var accepted = refs.send(ref model.total, channel.NOWAIT);
var reply = proxy.relay(carrier); // Limbo declares a typed byte-array channel.
```

In the [paired example](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md),
`total` is a live `big` published by DisVM. The Limbo RPC updates it and
returns the same descriptor on another channel. [Native relay declaration](../../lib/styxrpc/tests/flashvm/ref-carrier_library.b)
