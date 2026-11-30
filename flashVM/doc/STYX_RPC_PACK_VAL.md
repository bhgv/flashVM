# vfs.pack

[Русский](STYX_RPC_PACK_VAL.ru.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
vfs.pack(value [, flags])
```

Pass a value, a complete `SRecord`, or `SRecordData`. The default and
`channel.SRECORD` return a complete `SRecord`. `channel.SRECORD_DATA`
returns a body with metadata. A complete record keeps its wire bytes.
A standalone body receives the bytes tag. `channel.COPY` reads live
members of an ordinary graph into its snapshot. A view packed by reference
holds a lease for any named cells. The frame limit is 8192 bytes. Invalid flags or unavailable references raise an error.

```actionscript
var record = vfs.pack("OK");
var body = vfs.pack("OK", channel.SRECORD_DATA);
port.send(record);
port.send(body);
```

Use `record.bytes()` when a by-value RPC parameter explicitly contains a complete frame as a byte array. [vfs.unpack](STYX_RPC_UNPACK_VAL.md)
