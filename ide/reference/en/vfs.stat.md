# vfs.stat

[Русский](../ru/vfs.stat.md)

Read file metadata and a status code in a fixed-position result.

## Syntax

```actionscript
vfs.stat(path:String):Array
```

## Parameters

- `path` — Ordinary file or directory in the attached tree. A relative name starts at the working directory.

## Result and errors

Returns `[status, lengthHigh, lengthLow, mode, directory]`. On success `status` is `0`, the size words are unsigned 32-bit integers and `directory` is Boolean. Other statuses indicate no admitted operation (`1`), confirmed failure (`2`) or unknown outcome (`3`). Check status before using the metadata. Failure metadata fields are zero or false.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

For a small existing file, the low word gives its byte length.

```actionscript
var info = vfs.stat("/notes.txt");
if (!info[0]) {
    trace(info[2]);
}
```

[vfs.attr](vfs.attr.md) · [fs.stat](fs.stat.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_SESSION.md) · [Implementation](../../../flashVM/src/styxrpc/session_vfs.c)
