# Date.setYear

[Русский](../ru/Date.setYear.md)

Replace the year using the legacy short-year convention using the host's local calendar.

## Syntax

```actionscript
setYear(year:Number):Number
```

## Parameters

- `year` — Values 0–99 are treated as years 1900–1999. Use setFullYear for an absolute year.

## Result and behavior

Mutates this Date and returns the new epoch milliseconds or NaN if invalid. Calendar arithmetic can carry overflowing components into adjacent fields. For negative timestamps SWF 4–7 preserves a signed within-day remainder. SWF 8 uses a nonnegative one.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setYear(2025);
trace(stamp.getFullYear());
```

## See also

[Date](Date.md) · [Date.getFullYear](Date.getFullYear.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setYear%28%29)
