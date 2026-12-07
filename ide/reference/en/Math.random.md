# Math.random

[Русский](../ru/Math.random.md)

Return a pseudorandom Number in the interval [0, 1). Scale and round it to choose a zero-based index.

## Syntax

```actionscript
random():Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.194 established the loaded operand-conversion order. The same operation is available in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Math.floor(Math.random() * 6));
```

## See also

[Math](Math.md) · [Math.floor](Math.floor.md) · [FlashVM implementation guide](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#random%28%29)
