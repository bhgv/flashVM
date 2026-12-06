# vfs.close

[Русский](../ru/vfs.close.md)

Close a named launch ticket and drop its retained status.

## Syntax

```actionscript
vfs.close(token:Number):Boolean
```

## Parameters

- `token` — Exact positive ticket returned by [launch](vfs.launch.md) on the same binding.

## Result and errors

Returns `true` after retiring the local ticket and closing its fid. A pending launch receives the service’s cancellation request on clunk. Unknown or already closed ticket numbers are invalid. An ordinary file handle instead exposes its own `file.close()` method.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

[vfs.launch](vfs.launch.md) · [vfs.status](vfs.status.md) · [vfs.open](vfs.open.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_SESSION.md) · [Implementation](../../../flashVM/src/styxrpc/session_launch.c)
