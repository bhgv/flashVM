# vfs.opendir

[Русский](../ru/vfs.opendir.md)

Open a directory fid and enumerate its entries in provider order.

## Syntax

```actionscript
vfs.opendir(path:String):Object
```

## Parameters

- `path` — Directory path starting at the attachment root or at its current working directory. The caller must be allowed to read it.

## Result and errors

Returns a directory object. `next_file()` advances to one metadata object, or `undefined` at EOF. `rewind()` restarts enumeration of the same directory identity. `close()` retires the fid. An entry can change during enumeration. A provider refusal, malformed directory response or retired fid reports an error.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

Prints the first entry’s name if the mounted root is nonempty.

```actionscript
var directory = vfs.opendir("/");
var entry = directory.next_file();
if (entry) {
    trace(entry.name);
}
directory.close();
```

[vfs.attr](vfs.attr.md) · [fs.list](fs.list.md) · [Provider guide](../../../flashVM/doc/STYX_VFS_DIR_REWIND.md) · [Implementation](../../../flashVM/src/styxrpc/os_open.c)
