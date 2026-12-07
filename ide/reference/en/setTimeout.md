# setTimeout

[Русский](../ru/setTimeout.md)

Schedule a single function invocation on the current context owner. The timeout is consumed before the callback runs.

## Syntax

```actionscript
setTimeout(callback:Function, delay:Number, [...arguments]):Number
```

## Parameters

- `callback` — Same-context Function to call after the delay.
- `delay` — Finite delay in milliseconds from 1 to 2147483647. Fractional values in range round down.
- `arguments` — Optional callback arguments, retained as shallow snapshots.

## Result and behavior

Returns a positive ID for clearTimeout. Delivery is driven by the host's timer polling and can occur later than the requested delay.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM 0.621 introduced this implementation. Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var ready = function(message) { trace(message); };
var pending = setTimeout(ready, 500, "Ready");
```

## See also

[clearTimeout](clearTimeout.md) · [setInterval](setInterval.md) · [getTimer](getTimer.md) · [FlashVM implementation guide](../../../flashVM/doc/TIMERS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#setTimeout%28%29)
