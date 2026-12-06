# vfs.read

[Русский](../ru/vfs.read.md)

Read an ordinary file at an explicit byte offset in one session operation.

## Syntax

```actionscript
vfs.read(path:String, offset:Number, count:Number):Array
```

## Parameters

- `path` — Ordinary file path in the session. Relative paths start at [pwd](styxRpc.pwd.md).
- `offset` — Exact integer byte position in `0..2⁵³−1`.
- `count` — Maximum bytes requested, an integer from `0` to `2048`.

## Result and errors

Returns `[status, bytes]`, where `bytes` is a dense Array of the confirmed prefix. `status` is `0` for success, `1` when no file operation was admitted, `2` for confirmed failure, or `3` for uncertainty. EOF gives success with an empty or short result. Invalid arguments fail before transfer. Use [open](vfs.open.md) for repeated reads on one fid.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

With `/notes.txt` available, trace shows how many of the first `64` bytes arrived.

```actionscript
var reply = vfs.read("/notes.txt", 0, 64);
if (!reply[0]) {
    var bytes = reply[1];
    trace(bytes.length);
}
```

[vfs.open](vfs.open.md) · [vfs.write](vfs.write.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_SESSION.md) · [Implementation](../../../flashVM/src/styxrpc/session_vfs.c)
