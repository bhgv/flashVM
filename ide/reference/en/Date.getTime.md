# Date.getTime

[Русский](../ru/Date.getTime.md)

Return the timestamp in milliseconds from the UTC epoch. Negative values precede the epoch.

## Syntax

```actionscript
getTime():Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(5000);
trace(stamp.getTime()); // 5000
```

## See also

[Date](Date.md) · [Date.valueOf](Date.valueOf.md) · [Date.setTime](Date.setTime.md) · [Date.UTC](Date.UTC.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getTime%28%29)
