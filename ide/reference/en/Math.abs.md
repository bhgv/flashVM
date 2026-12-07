# Math.abs

[Русский](../ru/Math.abs.md)

Return the magnitude of x. The result is nonnegative, so both negative and positive distances can use the same comparison.

## Syntax

```actionscript
abs(x:Number):Number
```

## Parameters

- `x` — Number to evaluate.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.abs(0 - 5)); // 5
```

## See also

[Math](Math.md) · [Math.sqrt](Math.sqrt.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#abs%28%29)
