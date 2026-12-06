# vfs.publishChannel

[Русский](../ru/vfs.publishChannel.md)

Reserved interface for accepting new Styx connections.

## Syntax

```actionscript
vfs.publishChannel(address:String, callback:Function):Void
```

## Parameters

- `address` — Nonempty String without embedded NUL.
- `callback` — Object supplied for the prospective connection handler. The current validation stub checks its type.

## Result and errors

The current implementation validates arguments and returns `undefined`. Accepting a connection and delivering a callback are reserved. To publish an ordinary callback node in the live session use [newNode](vfs.newNode.md).

## Availability

FlashVM extension name from 0.1990. Existing `publishchan` reaches the same validation stub.

[Provider guide](../../../flashVM/doc/STYX_RPC_PUBLISHCHAN.md) · [Implementation](../../../flashVM/src/styxrpc/session_channel.c)
