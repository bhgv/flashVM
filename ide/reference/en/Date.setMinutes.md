# Date.setMinutes

[Русский](../ru/Date.setMinutes.md)

Replace the minute of the hour using the host's local calendar.

## Syntax

```actionscript
setMinutes(minute:Number):Number
```

## Parameters

- `minute` — Minute within the hour, usually 0–59.

## Result and behavior

Mutates this Date and returns the new epoch milliseconds or NaN if invalid. Calendar arithmetic can carry overflowing components into adjacent fields.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setMinutes(30);
trace(stamp.getMinutes());
```

## See also

[Date](Date.md) · [Date.getMinutes](Date.getMinutes.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setMinutes%28%29)
