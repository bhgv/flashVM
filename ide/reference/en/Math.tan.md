# Math.tan

[Русский](../ru/Math.tan.md)

Return the tangent of an angle in radians. Near an odd multiple of π/2 a small rounding difference can produce a large finite result.

## Syntax

```actionscript
tan(x:Number):Number
```

## Parameters

- `x` — Angle in radians.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.tan(Math.PI / 4));
```

## See also

[Math](Math.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#tan%28%29)
