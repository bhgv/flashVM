# Boolean.toString

[Русский](../ru/Boolean.toString.md)

Return the lowercase text true or false for the stored Boolean value.

## Syntax

```actionscript
toString():String
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var flag = new Boolean(true);
trace(flag.toString()); // true
```

## See also

[Boolean](Boolean.md) · [Boolean.valueOf](Boolean.valueOf.md) · [FlashVM implementation guide](../../../flashVM/doc/BOOLEAN_LEGACY_CONVERSION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Boolean.html#toString%28%29)
