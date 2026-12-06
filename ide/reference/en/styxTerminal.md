# styxTerminal

[Русский](../ru/styxTerminal.md)

Exchange counted terminal frames between a paired SWF and its Limbo application.

## Result and errors

Each direction has room for one frame. Use [send](styxTerminal.send.md) to submit an output frame and [recv](styxTerminal.recv.md) to take an input frame and grant credit. Choose [enableNotifications](styxTerminal.enableNotifications.md) for a single-frame application driven by owner-loop events.

## Availability

FlashVM extension for a paired bidirectional terminal. The stock Limbo app supplies the input and output channels through UniBus.

[styxTerminal.bidir](styxTerminal.bidir.md) · [vfs](vfs.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_PLAYER.md) · [Implementation](../../../flashVM/src/styxrpc/player_terminal.c)
