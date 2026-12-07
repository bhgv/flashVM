# Math.atan

[Русский](../ru/Math.atan.md)

Return the principal angle in radians for the given tangent. Use atan2 when both vector coordinates are available.

## Syntax

```actionscript
atan(tangent:Number):Number
```

## Parameters

- `tangent` — Ratio of opposite to adjacent side.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.atan(1));
```

## See also

[Math](Math.md) · [Math.atan2](Math.atan2.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#atan%28%29)
