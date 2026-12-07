# Date.getUTCHours

[English](../en/Date.getUTCHours.md)

Читает час суток в UTC. Диапазон 0–23.

## Синтаксис

```actionscript
getUTCHours():Number
```

## Результат и поведение

Для недействительной даты результат равен NaN.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getUTCHours()); // 3
```

## См. также

[Date](Date.md) · [Date.getHours](Date.getHours.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getUTCHours%28%29)
