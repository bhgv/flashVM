# vfs.status

[Русский](../ru/vfs.status.md)

Read the attached session’s local state or query one named launch ticket.

## Syntax

```actionscript
vfs.status():Object
vfs.status(token:Number):Number
```

## Parameters

- `token` — An optional positive token returned by [launch](vfs.launch.md) on this same binding. Omit it for a session snapshot.

## Result and errors

With no arguments returns `{connected, channel}` without sending a request. `channel` is `"open"` or `"closed"` according to the observed local state. With a token, status `1` is pending, `2` successful, `3` failed and `0` uncertain. Terminal receipts stay cached until [close](vfs.close.md). An invalid or closed token is an argument error.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

A connected movie prints `open`.

```actionscript
var current = vfs.status();
trace(current.channel);
```

[vfs.launch](vfs.launch.md) · [vfs.close](vfs.close.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_STATUS.md) · [Implementation](../../../flashVM/src/styxrpc/session_launch.c)
