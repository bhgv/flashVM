# styxTerminal.enableNotifications

[Русский](../ru/styxTerminal.enableNotifications.md)

Schedule a single-frame movie through the terminal owner event loop.

## Syntax

```actionscript
styxTerminal.enableNotifications():Boolean
StyxTerminal.enableNotifications(handler:Function, traceStrings:Boolean = false):Boolean
```

## Parameters

- `handler` — optional AVM2 function to call on the movie owner. With no argument, the player calls the AVM1 root's `onTerminalEvent` method.

- `traceStrings` — pass `true` when the application keeps its temporary strings
  in managed values. The player starts [traced string collection](../../../flashVM/doc/GC_TRACED_STRINGS.md)
  on the movie owner before the first event. A native extension that retains a
  borrowed string between events must keep a GC root for that value.

## Result and errors

Returns `true` after setting notification mode. It calls the movie’s `onTerminalEvent()` on startup and later for terminal input, new send credit, window input, raster updates and scheduler work. A handler return below zero waits for the next event, zero requests another batch, and a positive value sets a delay in milliseconds. Use [recv](styxTerminal.recv.md) to release input credit.

## Availability

FlashVM extension for a paired bidirectional terminal. The stock Limbo app supplies the input and output channels through UniBus.

## Example

In a single-frame paired movie the owner waits between events and prints each delivered input frame.

```actionscript
_root.onTerminalEvent = function() {
    var frame = styxTerminal.recv(Channel.NOWAIT);
    if (frame) {
        trace(frame);
    }
    return 0 - 1;
};
var enabled = styxTerminal.enableNotifications();
```

[styxTerminal](styxTerminal.md) · [styxTerminal.recv](styxTerminal.recv.md) · [Async.post](Async.post.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_PLAYER.md) · [Implementation](../../../flashVM/src/styxrpc/player_terminal.c)
