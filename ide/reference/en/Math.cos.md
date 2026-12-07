# Math.cos

[Русский](../ru/Math.cos.md)

Return the cosine of an angle measured in radians. A degree value can be converted by multiplying it by Math.PI / 180.

## Syntax

```actionscript
cos(x:Number):Number
```

## Parameters

- `x` — Angle in radians.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.cos(60 * Math.PI / 180));
```

## See also

[Math](Math.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#cos%28%29)
