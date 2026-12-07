# Date.UTC

[Русский](../ru/Date.UTC.md)

Build epoch milliseconds from universal calendar components. This static operation can serve as the single argument to new Date.

## Syntax

```actionscript
UTC(year:Number, month:Number, [date:Number], [hour:Number], [minute:Number], [second:Number], [millisecond:Number]):Number
```

## Parameters

- `year` — Four-digit year, for example 2024.
- `month` — Month index, January 0 through December 11.
- `date` — Day of the month, starting at 1.
- `hour` — Hour of the day, usually 0–23.
- `minute` — Minute within the hour, usually 0–59.
- `second` — Second within the minute, usually 0–59.
- `millisecond` — Millisecond within the second, usually 0–999.

## Result and behavior

Year and month are required. Day defaults to 1, time fields to zero. Loaded FlashVM adds 1900 to a year below 100 and returns undefined if fewer than two components remain after argument conversion.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
trace(Date.UTC(1970, 0, 2)); // 86400000
```

## See also

[Date](Date.md) · [Date.getTime](Date.getTime.md) · [FlashVM implementation guide](../../../flashVM/doc/DATE_LEGACY_YEAR.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#UTC%28%29)
