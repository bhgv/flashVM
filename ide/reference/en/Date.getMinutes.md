# Date.getMinutes

[Русский](../ru/Date.getMinutes.md)

Read the minute within the hour in the host's local calendar. The result uses 0–59.

## Syntax

```actionscript
getMinutes():Number
```

## Result and behavior

An invalid Date produces NaN.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getMinutes());
```

## See also

[Date](Date.md) · [Date.getUTCMinutes](Date.getUTCMinutes.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_MINUTES.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getMinutes%28%29)
