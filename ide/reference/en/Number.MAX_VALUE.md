# Number.MAX_VALUE

[Русский](../ru/Number.MAX_VALUE.md)

Largest finite positive Number. Compare calculated magnitudes against this limit before storing a finite result.

## Syntax

```actionscript
MAX_VALUE:Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.10 introduced this implementation. Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
trace(isFinite(Number.MAX_VALUE)); // true
```

## See also

[Number](Number.md) · [isFinite](isFinite.md) · [Number.POSITIVE_INFINITY](Number.POSITIVE_INFINITY.md) · [FlashVM implementation guide](../../../flashVM/doc/STANDARD_NUMBER.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Number.html#MAX_VALUE)
