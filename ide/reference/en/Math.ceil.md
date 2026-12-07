# Math.ceil

[Русский](../ru/Math.ceil.md)

Return the smallest integer-valued Number greater than or equal to x. Ceiling a negative fraction moves it toward zero.

## Syntax

```actionscript
ceil(x:Number):Number
```

## Parameters

- `x` — Number to evaluate.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.ceil(0 - 22 / 10)); // -2
```

## See also

[Math](Math.md) · [Math.floor](Math.floor.md) · [Math.round](Math.round.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#ceil%28%29)
