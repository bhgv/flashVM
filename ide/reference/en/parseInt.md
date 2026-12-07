# parseInt

[Русский](../ru/parseInt.md)

Read an integer prefix in a chosen base. Supply the radix explicitly for consistent interpretation of numbers with leading zeroes.

## Syntax

```actionscript
parseInt(expression:String, [radix:Number]) : Number
```

## Parameters

- `expression` — Text containing the digits to read.
- `radix` — Optional base 2–36. Omitting it enables the loaded movie's prefix and version rules.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
trace(parseInt("2a", 16)); // 42
```

## See also

[parseFloat](parseFloat.md) · [Number.toString](Number.toString.md) · [isNaN](isNaN.md) · [FlashVM implementation guide](../../../flashVM/doc/NUMBER_LEGACY_CONVERSION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#parseInt%28%29)
