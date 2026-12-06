# vfs.cd

[Русский](../ru/vfs.cd.md)

Change the current directory of the attached Styx session. The same directory is visible to [styxRpc.cd](styxRpc.cd.md) and `os.cd`.

## Syntax

```actionscript
vfs.cd(path:String):Boolean
```

## Parameters

- `path` — Nonempty directory path. A leading slash starts at the attachment root. Relative components start at [pwd](vfs.pwd.md). The resolver stays inside the attachment.

## Result and errors

Returns `true` after verifying and replacing the working directory. Failure or cancellation preserves the old path. Previously opened fids keep their identities. The call may wait for a Styx reply.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

The attachment root is printed as `/`.

```actionscript
var changed = vfs.cd("/");
if (changed) {
    trace(vfs.pwd());
}
```

[Provider guide](../../../flashVM/doc/STYX_VFS_CD.md) · [Implementation](../../../flashVM/src/styxrpc/session_paths.c)
