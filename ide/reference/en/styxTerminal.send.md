# styxTerminal.send

[Русский](../ru/styxTerminal.send.md)

Queue one encoded terminal frame on the paired player's UniBus port. Use the existing terminal encoder so the receiver can match the command to the correct desktop turn.

## Syntax

```actionscript
styxTerminal.send(frame:String, [flags:Number]):Boolean
```

## Parameters

- `frame` — Encoded string from the terminal adapter. It begins with `fvd1:`. Length in UTF-8 bytes is 53–1077, including the 53-byte header and up to 1024 payload bytes.
- `flags` — Omit it or use `0` for the default. [Channel.NOWAIT](Channel.NOWAIT.md) (`1`) also requests a single attempt. The terminal checks credit immediately in both cases.

## Result and errors

`true` means the frame was copied to the queue and used the receiver’s credit. It does not confirm that the peer processed the command. `false` means that no frame was queued. A closed port, unavailable credit, an invalid frame or failed enqueue may cause this result. A value of the wrong type or an unknown flag is an argument error.

## Availability

FlashVM paired terminal extension. It needs a peer that opens the terminal UniBus port. In DesktopIDE that peer is the DisVM owner.

## Example

In the terminal adapter, keep a frame until the owner loop reports send credit again. The code below uses the already encoded `pendingFrame` from that adapter.

```actionscript
if (pendingFrame) {
    if (styxTerminal.send(pendingFrame, Channel.NOWAIT)) {
        pendingFrame = "";
    }
}
```

[Provider guide](../../../flashVM/doc/STYX_RPC_PLAYER.md)
