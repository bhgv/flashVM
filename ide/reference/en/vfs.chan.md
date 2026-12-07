# vfs.chan

[Русский](../ru/vfs.chan.md)

Open one participant in a named Styx channel inside the attached VFS. Each participant uses the same path and capacity.

## Syntax

```actionscript
vfs.chan(path:String[, slots:Number = 0[, mode:String = "mixed"]]):Object
```

For a local FlashVM channel, use [`new Channel([slots])`](types/Channel.md) or `vfs.chan([slots])` inside a paired session. Both accept ordinary ActionScript values without a declared element type.

Dis adapters use `vfs.chan(1, schema, slots[, fields])` for an outgoing channel argument and `vfs.chan(2, elementType, slots)` for a result endpoint. These selectors carry the schema required by the Dis interface.

## Parameters

- `path` — Absolute path from the session root or relative to the session’s [working directory](vfs.pwd.md). The server creates a binding at a free permitted name, or admits you to an existing channel.
- `slots` — Integer from 0 to 8. Zero waits for a matching sender or receiver. Positive values set the number of complete messages held in FIFO order.
- `mode` — Default receive view. `"mixed"` decodes values, `"srecord"` returns a complete [S-record](Channel.SRECORD.md), and `"bytes"` returns its [body](Channel.SRECORD_DATA.md).

## Result and errors

Returns the channel participant with `send`, `recv` and `delete` methods. An ordinary file at the path, a capacity mismatch or a missing provider fails. A full buffer or absent peer can block a send or receive. Closing the last participant removes the binding and drops unread messages. Use `delete()` for explicit release.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

First open `/jobs` with two slots in another participant. The send places one message in the queue. The other participant can read it after this handle is released.

```actionscript
var jobs = vfs.chan("/jobs", 2);
jobs.send("ready");
jobs.delete();
```

[Channel.COPY](Channel.COPY.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_NAMED_CHANNEL.md) · [Implementation](../../../flashVM/src/styxrpc/session_named_channel.cpp)
