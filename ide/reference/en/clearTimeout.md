# clearTimeout

[Русский](../ru/clearTimeout.md)

Cancel pending delivery using its timer ID. A missing, unknown or invalid ID leaves the queue unchanged.

## Syntax

```actionscript
clearTimeout(id:Number) : Void
```

## Parameters

- `id` — Positive ID allocated by registration in the same context.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM 0.621 introduced this implementation. Uses the same context scheduler in standalone and DisVM-paired playback.

## Example

```actionscript
var pending = setTimeout(function() { trace("late"); }, 500);
clearTimeout(pending);
```

## See also

[setTimeout](setTimeout.md) · [clearInterval](clearInterval.md) · [FlashVM implementation guide](../../../flashVM/doc/TIMERS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#clearTimeout%28%29)
