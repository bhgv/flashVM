# Date

[Русский](../ru/Date.md)

Store a timestamp as milliseconds from 1970-01-01 00:00:00 UTC. Instance methods project it into the host calendar or UTC.

## Syntax

```actionscript
Date([yearOrTimevalue:Number], [month:Number], [date:Number], [hour:Number], [minute:Number], [second:Number], [millisecond:Number])
```

## Parameters

- `yearOrTimevalue` — Single numeric argument gives epoch milliseconds. With a month argument it is the local calendar year.
- `month` — Month index, January 0 through December 11.
- `date` — Day of the month, starting at 1.
- `hour` — Hour of the day, usually 0–23.
- `minute` — Minute within the hour, usually 0–59.
- `second` — Second within the minute, usually 0–59.
- `millisecond` — Millisecond within the second, usually 0–999.

## Result and behavior

No arguments use the current clock. With components, day defaults to 1 and time fields to zero. Loaded FlashVM adds 1900 to component years below 100.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2));
trace(stamp.getUTCDate()); // 2
```

## See also

[Date.getTimezoneOffset](Date.getTimezoneOffset.md) · [Date.setTime](Date.setTime.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_CONVERSION.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html)
