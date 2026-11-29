# vfs.packValue

[Русский](STYX_RPC_PACK_VALUE.ru.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
vfs.packValue(value)
```

Samples one supported scalar, Object, Array or hybrid Table. Returns a dense Array of bytes containing one complete copied Styx value or graph. Aliases and cycles in the resulting graph are preserved. Ordinary inputs with live members can read the current source during sampling. An explicit root ref, an unsupported shape or a frame over 8192 bytes raises an error. Use the result as an `array of byte` argument. The byte Array belongs to the calling context.

Call on the owner of the playback or mounted task that provides this vfs object.

```actionscript
var bytes = vfs.packValue(table);
var result = proxy.transform(bytes);
```

[vfs.newTable](STYX_RPC_NEW_TABLE.md) · [vfs.unpackValue](STYX_RPC_UNPACK_VALUE.md) · [Paired tutorial](../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
