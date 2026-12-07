# Date.setTime

[Русский](../ru/Date.setTime.md)

Replace the stored instant directly using milliseconds from the epoch. This updates the same Date object.

## Syntax

```actionscript
setTime(millisecond:Number):Number
```

## Parameters

- `millisecond` — Epoch milliseconds. Negative inputs precede 1970.

## Result and behavior

Returns the stored timestamp or NaN for an invalid value. Loaded SWFs round a finite fractional timestamp down.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(0);
trace(stamp.setTime(3000)); // 3000
trace(stamp.getUTCSeconds()); // 3
```

## See also

[Date](Date.md) · [Date.getTime](Date.getTime.md) · [Date.UTC](Date.UTC.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setTime%28%29)
