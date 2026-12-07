# Date.toString

[Русский](../ru/Date.toString.md)

Format the represented instant as local calendar text. Use getTime or UTC component methods for locale-independent interchange.

## Syntax

```actionscript
toString():String
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.toString());
```

## See also

[Date](Date.md) · [Date.getTimezoneOffset](Date.getTimezoneOffset.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#toString%28%29)
