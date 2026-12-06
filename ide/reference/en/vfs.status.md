# vfs.status

[Русский](../ru/vfs.status.md)

Read the attached session’s local state.

## Syntax

```actionscript
vfs.status():Object
```

## Parameters

This method takes zero arguments.

## Result and errors

Returns the current local snapshot `{connected, channel}` without a network request.
`connected` is a Boolean. `channel` is `"open"` or `"closed"`. A recent
disconnect can take time to reach the local client.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

A connected movie prints `open`.

```actionscript
var current = vfs.status();
trace(current.channel);
```

[`vfs.call`](vfs.call.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_STATUS.md) · [Implementation](../../../flashVM/src/styxrpc/session_status.c)
