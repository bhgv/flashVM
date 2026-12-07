# Number.toString

[Русский](../ru/Number.toString.md)

Format a Number as text. For an integer, choose base 16 to produce hexadecimal digits.

## Syntax

```actionscript
toString([radix:Number]):String
```

## Parameters

- `radix` — Optional base 2–36. Defaults to decimal. FlashVM truncates fractional bases and falls back to ten when the result is out of range.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.10 introduced this implementation. Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var value = new Number(255);
trace(value.toString(16)); // ff
```

## See also

[Number](Number.md) · [parseInt](parseInt.md) · [Number.valueOf](Number.valueOf.md) · [FlashVM implementation guide](../../../flashVM/doc/NUMBER_LEGACY_RADIX.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Number.html#toString%28%29)
