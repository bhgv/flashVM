# Date.setUTCDate

[Русский](../ru/Date.setUTCDate.md)

Replace the day of the month using UTC.

## Syntax

```actionscript
setUTCDate(date:Number):Number
```

## Parameters

- `date` — Day of the month, starting at 1.

## Result and behavior

Mutates this Date and returns the new epoch milliseconds or NaN if invalid. Calendar arithmetic can carry overflowing components into adjacent fields. For negative timestamps SWF 4–7 preserves a signed within-day remainder. SWF 8 uses a nonnegative one.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setUTCDate(14);
trace(stamp.getUTCDate()); // 14
```

## See also

[Date](Date.md) · [Date.getUTCDate](Date.getUTCDate.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setUTCDate%28%29)
