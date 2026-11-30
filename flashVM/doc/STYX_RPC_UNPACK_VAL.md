# vfs.unpackVal

[Русский](STYX_RPC_UNPACK_VAL.ru.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp#L144)

```actionscript
vfs.unpackVal(bytes [, "legacy"])
```

Read one dense Array of at most 8192 bytes and decode a scalar or a copied graph. The new graph belongs to the caller and keeps the message’s internal object aliases. Malformed data, sparse bytes, a capability descriptor or an oversized frame raises an error. Decoding a copy performs no network I/O.

The default uses unified S-record framing. Pass `"legacy"` to use the original Styxnamed format.

Call on the owner of the playback or mounted task that provides this vfs object.

```actionscript
var table = vfs.unpackVal(result);
var count = table.next.count;
```

[vfs.newTable](STYX_RPC_NEW_TABLE.md) · [vfs.packVal](STYX_RPC_PACK_VAL.md) · [Paired tutorial](../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
