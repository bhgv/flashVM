# Date.getDay

[English](../en/Date.getDay.md)

Читает день недели в местном календаре хоста. Диапазон 0–6, воскресенье равно 0.

## Синтаксис

```actionscript
getDay():Number
```

## Результат и поведение

Для недействительной даты результат равен NaN.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getDay());
```

## См. также

[Date](Date.md) · [Date.getUTCDay](Date.getUTCDay.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getDay%28%29)
