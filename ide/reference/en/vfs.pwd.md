# vfs.pwd

[Русский](../ru/vfs.pwd.md)

Read the attached session’s current directory in canonical form.

## Syntax

```actionscript
vfs.pwd():String
```

## Result and errors

Returns a String with an initial slash. Initially it is `/`. It reads local session state without a request to the peer. Use [cd](vfs.cd.md) to change that state.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

A newly attached session prints `/`.

```actionscript
trace(vfs.pwd());
```

[styxRpc.pwd](styxRpc.pwd.md) · [vfs.open](vfs.open.md) · [Provider guide](../../../flashVM/doc/STYX_VFS_PWD.md) · [Implementation](../../../flashVM/src/styxrpc/session_paths.c)
