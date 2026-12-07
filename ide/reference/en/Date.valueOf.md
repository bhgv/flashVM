# Date.valueOf

[Русский](../ru/Date.valueOf.md)

Read the underlying timestamp, the same Number returned by getTime. Numeric conversion can use this method.

## Syntax

```actionscript
valueOf():Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(1500);
trace(stamp.valueOf()); // 1500
```

## See also

[Date](Date.md) · [Date.getTime](Date.getTime.md) · [Date.UTC](Date.UTC.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CONVERSION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#valueOf%28%29)
