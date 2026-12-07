# Math.asin

[Русский](../ru/Math.asin.md)

Return the angle in radians from −π/2 to π/2 whose sine is x. Values outside −1…1 return NaN.

## Syntax

```actionscript
asin(x:Number):Number
```

## Parameters

- `x` — Number in the closed interval −1 through 1.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.asin(1));
```

## See also

[Math](Math.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#asin%28%29)
