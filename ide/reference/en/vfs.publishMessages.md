# vfs.publishMessages

[Русский](../ru/vfs.publishMessages.md)

Publish a message root to the connected peer. A matching incoming record calls the configured receiver on the FlashVM owner.

## Syntax

```actionscript
vfs.publishMessages(name:String, receiver:Object, firstType:Array, [...otherTypes]):Object
```

## Parameters

- `name` — Single new root component relative to the connection root.
- `receiver` — Retained AS object whose methods accept the byte array and publication handle.
- `firstType` — Dense array [name, version, sendTag, receiveMethod]. Name is printable ASCII 1–63 bytes, version is nonzero UInt32 and sendTag is an exact UInt32.
- `otherTypes` — Up to 31 additional descriptors. Send tags must be distinct within the port. Omit the receive method for send-only and use tag zero for receive-only.

## Result and behavior

Returns a publication handle. Send replies inside the receiver callback and close the handle outside callbacks. The publication lasts until closure or movie/session teardown.

## Availability

- FlashVM extension available on the movie owner in a paired player with a local Styx publisher. Use the paired DisVM connection to consume it.

## Example

```actionscript
var receiver = new Object();
receiver.onSample = function(bytes, published) { published.send("app.sample", 1, bytes); };
var service = vfs.publishMessages("samples", receiver, ["app.sample", 1, 47, "onSample"]);
```

## See also

[vfs](vfs.md) · [vfs.openMessages](vfs.openMessages.md) · [vfs.srecord](vfs.srecord.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_PUBLISH_MESSAGES.md)
