# vfs.exec

[Русский](../ru/vfs.exec.md)

Invoke a peer’s executable callback node and return its byte reply.

## Syntax

```actionscript
vfs.exec(path:String[, args:Array|String[, capacity:Number]]):Array
```

## Parameters

- `path` — Ordinary session path to a node published with execute permission. At most 1024 bytes after normalization, excluding the leading slash.
- `args` — Optional dense Array of integers from 0 to 255 or a String copied as UTF-8. Omit the argument or use an empty Array or String for no input. The node receives up to 65,536 bytes.
- `capacity` — Optional reserved input and reply extent in bytes, from the input length through 65,536. The default is the input length. The runtime zero-pads the request up to this extent.

## Result and errors

Returns the confirmed byte reply, bounded by `capacity`. The call waits on the calling context and can be flushed in a paired worker. Invalid input is rejected before sending. A provider or transport error can follow execution on the peer. Keep synchronous callbacks free to reply before calling back into the waiting owner.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

Publish `/tools/apply` with an `x` permission in the peer. The caller sends four bytes and allows a reply of up to sixteen.

```actionscript
var response = vfs.exec("/tools/apply", [255, 40, 0, 23], 16);
trace(response.length);
```

[vfs.newNode](vfs.newNode.md) · [Provider guide](../../../flashVM/doc/STYX_VFS_EXEC.md) · [Implementation](../../../flashVM/src/styxrpc/session_exec.c)

For an exported module function with typed arguments, see [vfs.call](vfs.call.md).
