# setInterval

[Русский](../ru/setInterval.md)

Schedule repeated callback delivery on the current FlashVM context owner. A late poll delivers one callback and schedules the next interval from the sampled time.

## Syntax

```actionscript
setInterval(callback:Function, delay:Number, [...arguments]):Number
setInterval(object:Object, method:String, delay:Number, [...arguments]):Number
```

## Parameters

- `callback` — Same-context Function to call after the delay.
- `delay` — Finite delay in milliseconds from 1 to 2147483647. Fractional values in range round down.
- `arguments` — Optional callback arguments, retained as shallow snapshots.
- `object` — Same-context method receiver in the second form.
- `method` — Nonempty String method name. Resolves anew at delivery.

## Result and behavior

Returns a positive context-local ID. The timer retains argument objects and the callback until cancellation. Use clearInterval at teardown.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.621 introduced this implementation. Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

Run as SWF 8 in a player that polls timers. The cleanup timer cancels the repeating callback after about 2.5 seconds.

```actionscript
var tick = function() { trace("tick"); };
var repeating = setInterval(tick, 1000);
var cleanup = setTimeout(function() { clearInterval(repeating); }, 2500);
```

## See also

[clearInterval](clearInterval.md) · [setTimeout](setTimeout.md) · [getTimer](getTimer.md) · [FlashVM implementation guide](../../../flashVM/doc/TIMERS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#setInterval%28%29)
