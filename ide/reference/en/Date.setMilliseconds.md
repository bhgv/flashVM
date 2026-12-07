# Date.setMilliseconds

[Русский](../ru/Date.setMilliseconds.md)

Replace the millisecond within the second using the host's local calendar.

## Syntax

```actionscript
setMilliseconds(millisecond:Number):Number
```

## Parameters

- `millisecond` — Millisecond within the second, usually 0–999.

## Result and behavior

Mutates this Date and returns the new epoch milliseconds or NaN if invalid. Calendar arithmetic can carry overflowing components into adjacent fields.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setMilliseconds(500);
trace(stamp.getMilliseconds());
```

## See also

[Date](Date.md) · [Date.getMilliseconds](Date.getMilliseconds.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_FIELDS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setMilliseconds%28%29)
