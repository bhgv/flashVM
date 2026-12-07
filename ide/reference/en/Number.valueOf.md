# Number.valueOf

[Русский](../ru/Number.valueOf.md)

Return the primitive Number stored in a numeric wrapper.

## Syntax

```actionscript
valueOf():Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.10 introduced this implementation. Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var value = new Number(6);
trace(value.valueOf() * 7); // 42
```

## See also

[Number](Number.md) · [Number.toString](Number.toString.md) · [FlashVM implementation guide](../../../flashVM/doc/STANDARD_NUMBER.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Number.html#valueOf%28%29)
