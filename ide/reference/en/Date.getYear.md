# Date.getYear

[Русский](../ru/Date.getYear.md)

Read the legacy year, measured from 1900 in the host's local calendar. Use getFullYear or getUTCFullYear for a four-digit year.

## Syntax

```actionscript
getYear():Number
```

## Result and behavior

An invalid Date produces NaN.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getYear());
```

## See also

[Date](Date.md) · [Date.getUTCYear](Date.getUTCYear.md) · [Date.getFullYear](Date.getFullYear.md) · [Date.getUTCFullYear](Date.getUTCFullYear.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getYear%28%29)
