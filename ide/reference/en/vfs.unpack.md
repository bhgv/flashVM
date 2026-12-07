# vfs.unpack

[Русский](../ru/vfs.unpack.md)

Decode a complete S-record or supported body view into the value a default receive would return.

## Syntax

```actionscript
vfs.unpack(value:Object):Object
```

## Parameters

- `value` — Complete SRecord, SRecordData view or dense byte Array holding a full checked frame.

## Result and behavior

A body view uses the original tag. The current pair must still own any referenced carrier ticket. A corrupted frame or retired ticket fails.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
var record = vfs.pack(42);
trace(vfs.unpack(record)); // 42
```

## See also

[vfs](vfs.md) · [vfs.pack](vfs.pack.md) · [vfs.srecord](vfs.srecord.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_UNPACK_VAL.md)
