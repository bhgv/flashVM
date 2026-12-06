# vfs.ready

[Русский](../ru/vfs.ready.md)

Check for a buffered message on the paired movie’s default mailbox.

## Syntax

```actionscript
vfs.ready():Boolean
```

## Result and errors

Returns `true` for any complete buffered record, including false, null or undefined values. It reads local readiness and leaves the record queued. To consume it, call [recv](vfs.recv.md).

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

The caller prints one pending message if the peer has queued it.

```actionscript
if (vfs.ready()) {
    trace(vfs.recv());
}
```

[vfs.recv](vfs.recv.md) · [vfs.send](vfs.send.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_CHAN_READY.md) · [Implementation](../../../flashVM/src/styxrpc/session_channel.c)
