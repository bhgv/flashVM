# Date.setUTCHours

[Русский](../ru/Date.setUTCHours.md)

Replace the hour of the day using UTC.

## Syntax

```actionscript
setUTCHours(hour:Number, [minute:Number], [second:Number], [millisecond:Number]):Number
```

## Parameters

- `hour` — Hour of the day, usually 0–23.
- `minute` — Minute within the hour, usually 0–59. Omit it to retain the current component.
- `second` — Second within the minute, usually 0–59. Omit it to retain the current component.
- `millisecond` — Millisecond within the second, usually 0–999. Omit it to retain the current component.

## Result and behavior

Mutates this Date and returns the new epoch milliseconds or NaN if invalid. Calendar arithmetic can carry overflowing components into adjacent fields.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setUTCHours(11);
trace(stamp.getUTCHours()); // 11
```

## See also

[Date](Date.md) · [Date.getUTCHours](Date.getUTCHours.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setUTCHours%28%29)
