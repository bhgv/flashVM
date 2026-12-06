# vfs.write

[Русский](../ru/vfs.write.md)

Write bytes into an existing ordinary file at a specified byte offset.

## Syntax

```actionscript
vfs.write(path:String, offset:Number, bytes:Array):Array
```

## Parameters

- `path` — Writable ordinary file in the session.
- `offset` — Exact nonnegative byte offset up to `2⁵³−1`.
- `bytes` — A dense Array of at most `2048` own integer values from `0` to `255`. The runtime reads the input before sending.

## Result and errors

Returns `[status, confirmedCount]`. The count describes acknowledged bytes and can be shorter than the input. Status `0` is success, `1` is no admitted file operation, `2` is confirmed failure and `3` is uncertainty. A failed tail can follow a confirmed prefix. Check the existing content and acknowledgement before replaying an uncertain write.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

Prepare an existing writable scratch file. With full acknowledgement the first two bytes become `42` in ASCII and the values printed are `0` and `2`.

```actionscript
var result = vfs.write("/reference-scratch.txt", 0, [52, 50]);
trace(result[0]);
trace(result[1]);
```

[vfs.read](vfs.read.md) · [vfs.open](vfs.open.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_SESSION.md) · [Implementation](../../../flashVM/src/styxrpc/session_vfs.c)
