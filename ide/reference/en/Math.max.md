# Math.max

[Русский](../ru/Math.max.md)

Return the larger of the first two numbers. Call twice to compare three values in loaded AVM1.

## Syntax

```actionscript
max(x:Number, y:Number):Number
```

## Parameters

- `x` — Number to evaluate.
- `y` — Number to evaluate.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.max(Math.max(2, 8), 3)); // 8
```

## See also

[Math](Math.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#max%28%29)
