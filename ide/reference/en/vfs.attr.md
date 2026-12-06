# vfs.attr

[Русский](../ru/vfs.attr.md)

Read named metadata fields for an ordinary path in the mounted tree.

## Syntax

```actionscript
vfs.attr(path:String[, root:String = "/"]):Object
```

## Parameters

- `path` — Absolute path or relative to the session’s current directory.
- `root` — Optional selector. The accepted value `"/"` selects this session’s mount root.

## Result and errors

Returns `name`, `directory`, `mode`, and unsigned 32-bit `lengthHigh` and `lengthLow`. The convenience field `length` is exact for representable lengths through `2⁵³−1` and `undefined` for larger lengths. This call can wait for Styx I/O. Invalid paths, provider errors and cancellation propagate.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

For an existing small file, this prints its basename and byte length.

```actionscript
var info = vfs.attr("/notes.txt");
trace(info.name);
trace(info.length);
```

[vfs.stat](vfs.stat.md) · [vfs.opendir](vfs.opendir.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_OS.md) · [Implementation](../../../flashVM/src/styxrpc/os_open.c)
