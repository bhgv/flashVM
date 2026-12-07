# Math.log

[Русский](../ru/Math.log.md)

Return the natural logarithm, based on e. A positive argument gives the usual logarithm, zero gives negative infinity, and a negative argument gives NaN.

## Syntax

```actionscript
log(x:Number):Number
```

## Parameters

- `x` — Positive input in the real domain.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.log(Math.E)); // 1
```

## See also

[Math](Math.md) · [Math.exp](Math.exp.md) · [Math.LN10](Math.LN10.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#log%28%29)
