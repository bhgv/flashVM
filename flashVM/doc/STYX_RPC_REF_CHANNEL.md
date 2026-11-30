# vfs.refChannel

[Русский](STYX_RPC_REF_CHANNEL.ru.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
var refs = vfs.refChannel(carrier [, "legacy"]);
```

Wrap an already open typed `chan of array of byte` on the paired session. Obtain `carrier` from a native RPC method or create it with `vfs.localChannel("a[y]", slots)`. A method expecting the typed channel takes the original `carrier`.

The returned Object has [send](STYX_RPC_REF_CHANNEL_SEND.md) and [recv](STYX_RPC_REF_CHANNEL_RECV.md). The default uses [unified S-records](UNIBUS_SRECORD.md#typed-byte-carrier-and-default-exchange) of up to 8192 bytes. It supports copied values, cyclic graphs, published export references and named cells. For named cells, the registry holds leases behind a one-shot ticket. Keep exact exports published while receivers may use them. The `"legacy"` mode selects the previous wire format. In Limbo, use it with `packlegacy` and `unpacklegacy`.

Construction performs no wire I/O. It raises an error for an unavailable pair, closed channel, wrong arity or element shape. The wrapper retains the channel object. Close the original carrier to end its lifetime.

```actionscript
var carrier = vfs.localChannel("a[y]", 1);
var refs = vfs.refChannel(carrier);
var sent = refs.send([ref model.total], channel.NOWAIT);
var reply = proxy.relay(carrier);
```

The Limbo side reads and writes frames using [Styxnamed.unpack](../../disVM/runtime/styx-named-api/unpack.md) and [Styxnamed.pack](../../disVM/runtime/styx-named-api/pack.md). See the [typed relay and native group example](../../lib/styxrpc/tests/flashvm/AGGREGATE.md).

For a copied RPC parameter or result without a channel, use [vfs.packVal](STYX_RPC_PACK_VAL.md) or [vfs.unpackVal](STYX_RPC_UNPACK_VAL.md) with `array of byte`.

For a buffered queue that owns incoming named-registry cell leases, use [`vfs.chan(path, slots)`](STYX_RPC_NAMED_CHANNEL.md).
