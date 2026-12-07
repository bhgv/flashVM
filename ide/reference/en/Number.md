# Number

[Русский](../ru/Number.md)

Convert a value to an AVM1 Number. Call Number(value) for a primitive or construct a wrapper with new Number(value).

## Syntax

```actionscript
Number(num:Object)
```

## Parameters

- `num` — Input to convert. An omitted argument yields zero. Loaded SWF 4–6 converts explicit undefined to zero, while SWF 7–8 converts it to NaN.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM 0.10 introduced this implementation. Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var wrapped = new Number("42");
trace(wrapped.valueOf()); // 42
```

## See also

[Number.valueOf](Number.valueOf.md) · [isNaN](isNaN.md) · [parseInt](parseInt.md) · [FlashVM implementation guide](../../../flashVM/doc/NUMBER_LEGACY_CONVERSION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Number.html)
