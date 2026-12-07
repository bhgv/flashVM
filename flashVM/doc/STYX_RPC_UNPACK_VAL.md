# vfs.unpack

[Русский](STYX_RPC_UNPACK_VAL.ru.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
vfs.unpack(value)
```

Pass an `SRecord`, an `SRecordData` view from `pack` or `recv`, or a
complete record as bytes. The result matches an unflagged `recv`.
A body view uses its source tag. A carrier ticket is claimed in the
current pair. An invalid record or a retired ticket raises an error.

```actionscript
var value = vfs.unpack(port.recv(Channel.SRECORD_DATA));
```

[vfs.pack](STYX_RPC_PACK_VAL.md)
