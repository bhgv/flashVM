# Math.pow

[Русский](../ru/Math.pow.md)

Return x to the power y. A negative base with a noninteger exponent can produce NaN in the real-number domain.

## Syntax

```actionscript
pow(x:Number, y:Number):Number
```

## Parameters

- `x` — Base.
- `y` — Exponent.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.pow(2, 8)); // 256
```

## See also

[Math](Math.md) · [Math.sqrt](Math.sqrt.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#pow%28%29)
