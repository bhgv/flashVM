# Math

[Русский](../ru/Math.md)

Evaluate trigonometric and numerical operations on Number values. The shared Math object supplies π, logarithm bases and square-root constants.

## Syntax

```actionscript
Math
```

## Result and behavior

FlashVM converts the first two arguments in order. min and max examine only those two, so nest calls to compare more values.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var degrees = 30;
var radians = degrees * Math.PI / 180;
trace(Math.round(100 * Math.sin(radians))); // 50
```

## See also

[Math.sin](Math.sin.md) · [Math.PI](Math.PI.md) · [Math.round](Math.round.md) · [Number](Number.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html)
