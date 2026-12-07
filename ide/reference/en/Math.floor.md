# Math.floor

[Русский](../ru/Math.floor.md)

Return the greatest integer-valued Number less than or equal to x. A negative fraction rounds down toward minus infinity.

## Syntax

```actionscript
floor(x:Number):Number
```

## Parameters

- `x` — Number to evaluate.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.floor(0 - 22 / 10)); // -3
```

## See also

[Math](Math.md) · [Math.ceil](Math.ceil.md) · [Math.round](Math.round.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#floor%28%29)
