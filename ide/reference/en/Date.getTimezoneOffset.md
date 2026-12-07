# Date.getTimezoneOffset

[Русский](../ru/Date.getTimezoneOffset.md)

Return UTC minus local time, in minutes, for the represented instant. An offset east of UTC has a negative value.

## Syntax

```actionscript
getTimezoneOffset():Number
```

## Result and behavior

The local calendar depends on the host's timezone and daylight-saving configuration.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getTimezoneOffset());
```

## See also

[Date](Date.md) · [Date.getHours](Date.getHours.md) · [Date.getUTCHours](Date.getUTCHours.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getTimezoneOffset%28%29)
