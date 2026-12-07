# vfs.srecordData

[Русский](../ru/vfs.srecordData.md)

Create a body view from a byte array. A body can be nested or used with a tag to build a complete S-record.

## Syntax

```actionscript
vfs.srecordData(bytes:Array):Object
```

## Parameters

- `bytes` — Dense Array of exact byte values 0–255.

## Result and behavior

The view owns the copied bytes. Its bytes method produces an independent array.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
var body = vfs.srecordData([0, 255]);
trace(vfs.hexBytes(body.bytes())); // 00ff
```

## See also

[vfs](vfs.md) · [vfs.srecord](vfs.srecord.md) · [vfs.pack](vfs.pack.md) · [vfs.hexBytes](vfs.hexBytes.md) · [FlashVM implementation guide](../../../flashVM/doc/UNIBUS_SRECORD.md)
