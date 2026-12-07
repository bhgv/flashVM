# vfs.recv

[Русский](../ru/vfs.recv.md)

Consume one buffered record from the paired movie’s default mailbox.

## Syntax

```actionscript
vfs.recv([flags:Number = 0]):Object
```

## Parameters

- `flags` — Omit for the decoded value. [SRECORD](Channel.SRECORD.md) selects the complete record and [SRECORD_DATA](Channel.SRECORD_DATA.md) selects its body. The two view flags are mutually exclusive.

## Result and errors

Returns the next value or record view immediately. With no available message it returns `undefined`. Use [ready](vfs.ready.md) before receiving if a queued `undefined` must be distinguished from an empty queue. Invalid flags fail before dequeue.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

[vfs.ready](vfs.ready.md) · [vfs.send](vfs.send.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_CHAN_RECV.md) · [Implementation](../../../flashVM/src/styxrpc/session_channel.c)
