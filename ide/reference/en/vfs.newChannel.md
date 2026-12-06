# vfs.newChannel

[Русский](../ru/vfs.newChannel.md)

Reserved interface for opening a session to a second peer.

## Syntax

```actionscript
vfs.newChannel(address:String):Void
```

## Parameters

- `address` — Nonempty String without embedded NUL. The final connection address grammar remains reserved.

## Result and errors

The current implementation validates the argument and returns `undefined`. Programmatic creation of a new connection through this method remains reserved. Use [chan](vfs.chan.md) for a named channel on the existing attachment.

## Availability

FlashVM extension name from 0.1990. Existing `newchan` uses the same validation stub.

[Provider guide](../../../flashVM/doc/STYX_RPC_NEWCHAN.md) · [Implementation](../../../flashVM/src/styxrpc/session_channel.c)
