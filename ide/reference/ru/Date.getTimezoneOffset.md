# Date.getTimezoneOffset

[English](../en/Date.getTimezoneOffset.md)

Возвращает разность UTC и местного времени в минутах для выбранного момента. К востоку от UTC смещение отрицательное.

## Синтаксис

```actionscript
getTimezoneOffset():Number
```

## Результат и поведение

Местный календарь зависит от часового пояса хоста и правил перехода на летнее время.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getTimezoneOffset());
```

## См. также

[Date](Date.md) · [Date.getHours](Date.getHours.md) · [Date.getUTCHours](Date.getUTCHours.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getTimezoneOffset%28%29)
