# vfs.openMessages

[Русский](../ru/vfs.openMessages.md)

Open a published UniBus message port and register its named types for the connection.

## Syntax

```actionscript
vfs.openMessages(root:String, firstType:Array, [...otherTypes]):Object
```

## Parameters

- `root` — Published port component, or null for the default UniBus port.
- `firstType` — Dense array [name, version, sendTag, receiveMethod]. Name is printable ASCII 1–63 bytes, version is nonzero UInt32 and sendTag is an exact UInt32.
- `otherTypes` — Up to 31 additional descriptors. Send tags must be distinct within the port. Omit the receive method for send-only and use tag zero for receive-only.

## Result and behavior

Returns a port with send, pump and close. A send copies up to 16,384 bytes. Pump flushes queued output and delivers replies on the owner. Opening and pumping can wait for the peer. Close when finished.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

Expose a peer port named samples with a matching app.sample version 1 registration before opening it.

```actionscript
var receiver = new Object();
receiver.onSample = function(bytes) { trace(vfs.hexBytes(bytes)); };
var port = vfs.openMessages("samples", ["app.sample", 1, 47, "onSample"]);
port.send("app.sample", 1, [42]);
port.pump(receiver);
port.close();
```

## See also

[vfs](vfs.md) · [vfs.publishMessages](vfs.publishMessages.md) · [vfs.hexBytes](vfs.hexBytes.md) · [FlashVM implementation guide](../../../flashVM/doc/STYX_RPC_OPEN_MESSAGES.md)
