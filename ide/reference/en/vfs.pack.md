# vfs.pack

[Русский](../ru/vfs.pack.md)

Encode a local value or reuse an existing S-record as a complete record or a body view.

## Syntax

```actionscript
vfs.pack(value:Object, [flags:Number]):Object
```

## Parameters

- `value` — AS value, complete SRecord or SRecordData view.
- `flags` — Optional codec flags. SRECORD selects the framed form, SRECORD_DATA selects a body view, and COPY snapshots supported live data.

## Result and behavior

The default is a complete SRecord. Frame limit is 8192 bytes for this helper. A packed reference can hold a lease tied to the current pair.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
var record = vfs.pack("OK");
trace(vfs.unpack(record)); // OK
```

## See also

[vfs](vfs.md) · [vfs.unpack](vfs.unpack.md) · [vfs.srecord](vfs.srecord.md) · [vfs.srecordData](vfs.srecordData.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_PACK_VAL.md)
