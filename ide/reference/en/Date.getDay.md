# Date.getDay

[Русский](../ru/Date.getDay.md)

Read the weekday in the host's local calendar. The result uses 0–6, Sunday is 0.

## Syntax

```actionscript
getDay():Number
```

## Result and behavior

An invalid Date produces NaN.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getDay());
```

## See also

[Date](Date.md) · [Date.getUTCDay](Date.getUTCDay.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getDay%28%29)
