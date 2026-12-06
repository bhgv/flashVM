# fs.stat

[Русский](../ru/fs.stat.md)

Read an ordinary file or directory’s metadata without retaining an open handle.

## Syntax

```actionscript
fs.stat(path:String):Array
```

## Parameters

- `path` — Nonempty path in the current FlashVM filesystem namespace. The selected provider must expose the entry.

## Result and errors

Returns four fields in order `[lengthHigh, lengthLow, mode, directory]`. The first two are unsigned 32-bit words of the exact 64-bit byte length. `mode` contains the provider’s mode bits and `directory` is Boolean. Lookup failures propagate. For a paired session call that returns an explicit status field, see [vfs.stat](vfs.stat.md).

## Availability

FlashVM extension for AS1/AS2. Embedders publish `fs` with `fvm_filesystem_install`. In the paired player the session is mounted at `/`, so the same call uses the mounted DisVM namespace.

## Example

For a known file shorter than 4 GiB, the low word gives its byte length.

```actionscript
var info = fs.stat("/notes.txt");
trace(info[1]);
```

[fs.open](fs.open.md) · [fs.list](fs.list.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_FILESYSTEM.md) · [Implementation](../../../flashVM/src/capi/filesystem_script_c.cpp)
