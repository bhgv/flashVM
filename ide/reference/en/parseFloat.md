# parseFloat

[Русский](../ru/parseFloat.md)

Read a decimal floating-point prefix from a string. Leading whitespace is allowed. Stop when the prefix ends and return NaN if no number begins there.

## Syntax

```actionscript
parseFloat(string:String) : Number
```

## Parameters

- `string` — Source text which can have a trailing unit.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
trace(parseFloat(" 12.5px")); // 12.5
```

## See also

[parseInt](parseInt.md) · [isNaN](isNaN.md) · [FlashVM implementation guide](../../../flashVM/doc/NUMBER_LEGACY_CONVERSION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#parseFloat%28%29)
