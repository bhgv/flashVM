# styxTerminal.bidir

[Русский](../ru/styxTerminal.bidir.md)

Check whether the current launch supplied a bidirectional terminal object.

## Syntax

```actionscript
styxTerminal.bidir:Boolean
```

## Result and errors

The paired player sets `bidir` to `true` when creating this object. Check the object’s presence before reading the property. Delivery still depends on current peer credit. Inspect [send](styxTerminal.send.md) and [recv](styxTerminal.recv.md) results to observe that state.

## Availability

FlashVM extension for a paired bidirectional terminal. The stock Limbo app supplies the input and output channels through UniBus.

## Example

A bidirectional launch prints `true`.

```actionscript
if (styxTerminal) {
    trace(styxTerminal.bidir);
}
```

[styxTerminal](styxTerminal.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_PLAYER.md) · [Implementation](../../../flashVM/src/styxrpc/player_terminal.c)
