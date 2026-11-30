# vfs.packVal

[Русский](STYX_RPC_PACK_VAL.ru.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp#L115)

```actionscript
vfs.packVal(val [, "legacy"])
```

Samples one supported scalar, Object, Array or hybrid Table. Returns a dense Array of bytes containing one complete copied Styx value or graph. Aliases and cycles in the resulting graph are preserved. Ordinary inputs with live members can read the current source during sampling. An explicit root ref, an unsupported shape or a frame over 8192 bytes raises an error. Use the result as an `array of byte` argument. The byte Array belongs to the calling context.

The default uses unified S-record framing. Pass `"legacy"` to use the original Styxnamed format.

Call on the owner of the playback or mounted task that provides this vfs object.

```actionscript
var bytes = vfs.packVal(table);
var result = proxy.transform(bytes);
```

[vfs.newTable](STYX_RPC_NEW_TABLE.md) · [vfs.unpackVal](STYX_RPC_UNPACK_VAL.md) · [Paired tutorial](../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
