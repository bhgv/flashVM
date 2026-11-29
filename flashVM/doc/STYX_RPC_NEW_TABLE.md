# vfs.newTable

[Русский](STYX_RPC_NEW_TABLE.ru.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
vfs.newTable()
```

Allocates one independent, empty hybrid Table on the playback owner. It accepts no arguments and returns the new Table. Numeric indices and string fields have separate key domains. The FlashVM context owns the object and collects it with other values. The call does no Styx I/O. Invalid arity or allocation failure raises an error.

Call on the owner of the playback or mounted task that provides this vfs object.

```actionscript
var table = vfs.newTable();
table[2] = 7;
table["2"] = "name";
table.loop = table;
```

[vfs.packValue](STYX_RPC_PACK_VALUE.md) · [vfs.unpackValue](STYX_RPC_UNPACK_VALUE.md) · [Paired tutorial](../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
