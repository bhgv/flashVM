# Math.min

[Русский](../ru/Math.min.md)

Return the smaller of the first two numbers. It can cap a computed value at an upper bound.

## Syntax

```actionscript
min(x:Number, y:Number):Number
```

## Parameters

- `x` — Number to evaluate.
- `y` — Number to evaluate.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.min(15, 10)); // 10
```

## See also

[Math](Math.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#min%28%29)
