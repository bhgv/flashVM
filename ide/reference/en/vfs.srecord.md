# vfs.srecord

[Русский](../ru/vfs.srecord.md)

Verify an encoded UniBus record or build one from a tag and payload bytes. The framed view has a bytes method that copies the wire representation.

## Syntax

```actionscript
vfs.srecord(bytes:Array):Object
vfs.srecord(tag:Number, body:Object):Object
```

## Parameters

- `bytes` — Complete encoded frame in the one-argument form.
- `tag` — Numeric schema tag in the two-argument form. Use the tag agreed for this direction and port.
- `body` — Raw byte array or SRecordData containing the payload.

## Result and behavior

Frame decoding verifies the length, checksums and tag. Use the port's own record-size and schema limits when transmitting.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
var body = vfs.srecordData([0, 255]);
var framed = vfs.srecord(12, body);
var copied = vfs.srecord(framed.bytes());
trace(copied.bytes().length);
```

## See also

[vfs](vfs.md) · [vfs.srecordData](vfs.srecordData.md) · [vfs.pack](vfs.pack.md) · [vfs.openMessages](vfs.openMessages.md) · [FlashVM implementation guide](../../../flashVM/doc/UNIBUS_SRECORD.md)
