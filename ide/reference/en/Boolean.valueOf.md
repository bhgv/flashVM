# Boolean.valueOf

[Русский](../ru/Boolean.valueOf.md)

Return the Boolean primitive stored by a wrapper. Use it when branching on the stored value.

## Syntax

```actionscript
valueOf():Boolean
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var flag = new Boolean(false);
trace(flag.valueOf()); // false
```

## See also

[Boolean](Boolean.md) · [Boolean.toString](Boolean.toString.md) · [FlashVM implementation guide](../../../flashVM/doc/BOOLEAN_LEGACY_CONVERSION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Boolean.html#valueOf%28%29)
