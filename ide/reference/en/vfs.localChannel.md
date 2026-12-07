# vfs.localChannel

[Русский](../ru/vfs.localChannel.md)

Allocate a context-local typed queue for a Limbo call parameter. The peer borrows it only for the lifetime of the call.

## Syntax

```actionscript
vfs.localChannel(shape:String, slots:Number, [names:Array]):Object
```

## Parameters

- `shape` — Compact schema of the channel element, such as i for int, s for string or (is) for a record with two fields.
- `slots` — Exact integer 0–8. Zero selects a rendezvous.
- `names` — Optional dense list of 1–8 distinct UTF-8 field identifiers for a record shape. Supply one per direct field.

## Result and behavior

Returns an owner-local queue. Nonblocking send reports acceptance and a nonblocking receive on an empty queue returns undefined. Invalid shape or capacity is rejected before use.

## Availability

- FlashVM extension for a mounted session with DisVM. Call it from the movie or a worker context that supplies vfs.

## Example

```actionscript
var queue = vfs.localChannel("i", 1);
queue.send(42, channel.NOWAIT);
trace(queue.recv(channel.NOWAIT)); // 42
queue.close();
```

## See also

[vfs](vfs.md) · [vfs.resultChannel](vfs.resultChannel.md) · [vfs.chan](vfs.chan.md) · [FlashVM implementation guide](../../../flashVM/doc/ASINC_LOCAL_CHANNEL.md)
