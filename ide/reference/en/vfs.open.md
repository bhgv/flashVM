# vfs.open

[Русский](../ru/vfs.open.md)

Open an ordinary file and retain one Styx fid with a byte cursor.

## Syntax

```actionscript
vfs.open(path:String[, mode:String = "r"]):Object
```

## Parameters

- `path` — Absolute path in the attachment or relative to [pwd](styxRpc.pwd.md). Use [opendir](vfs.opendir.md) for a directory.
- `mode` — `"r"` reads by default. `"w"` opens an existing file for writes without truncating it. `"rw"` opens for both directions. `"wx"` creates a new file for writing and fails on an occupied name. Creation requires a writable parent and provider support.

## Result and errors

The file object has `read(count)`, `write(bytes)`, `seek(delta, origin)`, `len()`, `flush()`, `load()` and `close()`. Each `read` or `write` accepts up to 2048 bytes. `seek` accepts `"set"`, `"cur"` and `"end"`. `flush()` checks acknowledgement of pending writes. The peer determines persistence. Lookup and transfer errors propagate. Close promptly to retire the fid.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

Prepare a text file in the attached VFS. The read gives the confirmed prefix up to `64` bytes, with an empty Array at EOF.

```actionscript
var file = vfs.open("/notes.txt", "r");
var bytes = file.read(64);
file.close();
trace(bytes.length);
```

[fs.open](fs.open.md) · [vfs.read](vfs.read.md) · [vfs.attr](vfs.attr.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_OS.md) · [Implementation](../../../flashVM/src/styxrpc/os_open.c)
