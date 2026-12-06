# vfs.rm

[Русский](../ru/vfs.rm.md)

Remove an ordinary file or an empty directory from the attached VFS.

## Syntax

```actionscript
vfs.rm(path:String):Boolean
```

## Parameters

- `path` — An ordinary removable entry. Relative names start at the shared current directory.

## Result and errors

Returns `true` after confirmation. The root, reserved service paths and nonempty directories are protected. Native filesystem entries in the stock pair support removal subject to permission. Refusal or an uncertain result raises an error. Inspect the path before repeating an uncertain removal.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

Use a writable mounted root with this name free. The sample creates and removes its own empty directory.

```actionscript
var created = vfs.mkdir("/reference-folder");
if (created) {
    trace(vfs.rm("/reference-folder"));
}
```

[vfs.mkdir](vfs.mkdir.md) · [Provider guide](../../../flashVM/doc/STYX_VFS_RM.md) · [Implementation](../../../flashVM/src/styxrpc/session_paths.c)
