# vfs.mkdir

[Русский](../ru/vfs.mkdir.md)

Create one directory in the attached VFS.

## Syntax

```actionscript
vfs.mkdir(path:String):Boolean
```

## Parameters

- `path` — Unused ordinary name in an existing writable parent directory. Relative names start at [pwd](styxRpc.pwd.md).

## Result and errors

Returns `true` after the peer confirms creation. A name conflict, protected path, permission error or provider refusal raises an error. The call may wait for Styx I/O. Inspect directory state before repeating an uncertain creation.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

Use a writable mounted root with the name `reference-folder` free. The sample prints `true` and removes the empty directory it created.

```actionscript
var created = vfs.mkdir("/reference-folder");
trace(created);
vfs.rm("/reference-folder");
```

[vfs.rm](vfs.rm.md) · [vfs.opendir](vfs.opendir.md) · [Provider guide](../../../flashVM/doc/STYX_VFS_MKDIR.md) · [Implementation](../../../flashVM/src/styxrpc/session_paths.c)
