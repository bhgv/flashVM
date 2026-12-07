# Date.getUTCDate

[Русский](../ru/Date.getUTCDate.md)

Read the day of the month in UTC. The result uses 1–31.

## Syntax

```actionscript
getUTCDate():Number
```

## Result and behavior

An invalid Date produces NaN.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getUTCDate()); // 2
```

## See also

[Date](Date.md) · [Date.getDate](Date.getDate.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getUTCDate%28%29)
