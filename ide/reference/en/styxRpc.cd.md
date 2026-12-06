# styxRpc.cd

[Русский](../ru/styxRpc.cd.md)

Change the current directory of the movie’s attached Styx session. The paired player's `vfs`, `os` and `styxRpc` names share the same session and directory. Use it before looking up several files in the same directory.

## Syntax

```actionscript
styxRpc.cd(path:String):Boolean
```

## Parameters

- `path` — One nonempty directory path. A leading slash starts at the attachment root. A relative path starts at [pwd](styxRpc.pwd.md). The resolver folds dot, dot-dot and repeated slashes. It keeps traversal inside the attachment root.

## Result and errors

Returns `true` after opening the directory and replacing the working path. A malformed or hidden service path is an argument error. A failed open or cancelled task leaves the working directory intact. The call may wait for Styx I/O. Previously opened handles keep their fids.

## Availability

FlashVM extension for a live Styx session. DisVM supplies the VFS in the stock pair. From FlashVM 0.1990 the same object is also available as `styxRpc`. Existing `styxrpc.cd`, `vfs.cd` and `os.cd` use the same implementation.

## Example

Create `/work` in the mounted VFS before running this SWF. Trace should show `/work`.

```actionscript
if (styxRpc.cd("/work")) {
    trace(styxRpc.pwd());
}
```

[Provider guide](../../../flashVM/doc/STYX_VFS_CD.md)
