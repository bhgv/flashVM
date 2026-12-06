# styxTerminal.recv

[Русский](../ru/styxTerminal.recv.md)

Read the next counted terminal frame and free its receive slot.

## Syntax

```actionscript
styxTerminal.recv([flags:Number = 0]):String
```

## Parameters

- `flags` — Omit the flag, pass `0`, or pass [NOWAIT](channel.NOWAIT.md). The terminal checks one local slot immediately.

## Result and errors

Returns the received `fvd1` String or `undefined` if the slot is empty. Successful receipt returns credit for the next incoming frame. Malformed flags or a failed conversion report an error. The caller runs on the movie owner.

## Availability

FlashVM extension for a paired bidirectional terminal. The stock Limbo app supplies the input and output channels through UniBus.

## Example

Call from a terminal event or frame callback while a Limbo peer is attached.

```actionscript
var frame = styxTerminal.recv(channel.NOWAIT);
if (frame) {
    trace(frame);
}
```

[styxTerminal.send](styxTerminal.send.md) · [styxTerminal.enableNotifications](styxTerminal.enableNotifications.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_PLAYER.md) · [Implementation](../../../flashVM/src/styxrpc/player_terminal.c)
