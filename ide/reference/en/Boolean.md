# Boolean

[Русский](../ru/Boolean.md)

Convert a value to true or false. Calling Boolean(value) returns a primitive. Use new Boolean(value) when an object wrapper is required.

## Syntax

```actionscript
Boolean([value:Object])
```

## Parameters

- `value` — Value to convert. The constructor defaults to false when omitted.

## Result and behavior

FlashVM 0.192 aligned loaded string coercion. In SWF 4–6 string truth uses numeric conversion. In SWF 7–8 a nonempty string is true.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var flag = new Boolean(false);
trace(flag.valueOf()); // false
trace(Boolean(1)); // true
```

## See also

[Boolean.valueOf](Boolean.valueOf.md) · [Boolean.toString](Boolean.toString.md) · [FlashVM implementation guide](../../../flashVM/doc/BOOLEAN_LEGACY_CONVERSION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Boolean.html)
