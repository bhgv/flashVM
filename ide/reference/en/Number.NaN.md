# Number.NaN

[Русский](../ru/Number.NaN.md)

Sentinel for an undefined numeric result. Use isNaN to detect it.

## Syntax

```actionscript
NaN:Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.10 introduced this implementation. Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
trace(isNaN(Number.NaN)); // true
```

## See also

[Number](Number.md) · [isNaN](isNaN.md) · [FlashVM implementation guide](../../../flashVM/doc/STANDARD_NUMBER.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Number.html#NaN)
