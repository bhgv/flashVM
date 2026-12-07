# Math.round

[Русский](../ru/Math.round.md)

Return the nearest integer-valued Number, choosing toward positive infinity at an exact half.

## Syntax

```actionscript
round(x:Number):Number
```

## Parameters

- `x` — Number to evaluate.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.round(0 - 3 / 2)); // -1
```

## See also

[Math](Math.md) · [Math.floor](Math.floor.md) · [Math.ceil](Math.ceil.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#round%28%29)
