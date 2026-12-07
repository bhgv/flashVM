# clearInterval

[Русский](../ru/clearInterval.md)

Cancel pending delivery using its timer ID. A missing, unknown or invalid ID leaves the queue unchanged.

## Syntax

```actionscript
clearInterval(intervalID:Number) : Void
```

## Parameters

- `intervalID` — Positive ID allocated by registration in the same context.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.621 introduced this implementation. Uses the same context scheduler in standalone and DisVM-paired playback.

## Example

```actionscript
var pending = setInterval(function() { trace("late"); }, 500);
clearInterval(pending);
```

## See also

[setInterval](setInterval.md) · [clearTimeout](clearTimeout.md) · [FlashVM implementation guide](../../../flashVM/doc/TIMERS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#clearInterval%28%29)
