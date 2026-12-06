# vfs.send

[Русский](../ru/vfs.send.md)

Submit one value to the paired movie’s default application mailbox.

## Syntax

```actionscript
vfs.send(value:Object[, flags:Number = 0]):Boolean
```

## Parameters

- `value` — A supported scalar or a value encodable by the negotiated S-record schema. The complete default-mailbox record limit is 16,384 bytes.
- `flags` — Use [SRECORD](channel.SRECORD.md) for a complete record or [SRECORD_DATA](channel.SRECORD_DATA.md) for its body. Pass at most one view flag. The mailbox probes capacity immediately.

## Result and errors

Returns `true` when the SDK copies the value into the queue and `false` when the queue is full or the peer port is closed. It does not synchronously wait for a wire acknowledgement. Invalid flag arguments or values the codec cannot encode fail.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

With a peer attached to the mailbox, submit a two-byte record body and print whether it was queued.

```actionscript
var queued = vfs.send([0, 255], channel.SRECORD_DATA);
trace(queued);
```

[vfs.recv](vfs.recv.md) · [vfs.chan](vfs.chan.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_CHAN_SEND.md) · [Implementation](../../../flashVM/src/styxrpc/session_channel.c)
