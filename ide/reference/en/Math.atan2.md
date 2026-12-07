# Math.atan2

[Русский](../ru/Math.atan2.md)

Return the vector's direction in radians, choosing the quadrant from both coordinates. Pass y first and x second.

## Syntax

```actionscript
atan2(y:Number, x:Number):Number
```

## Parameters

- `y` — Vertical component.
- `x` — Horizontal component.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.round(Math.atan2(1, 0 - 1) * 180 / Math.PI)); // 135
```

## See also

[Math](Math.md) · [Math.atan](Math.atan.md) · [Math.PI](Math.PI.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#atan2%28%29)
