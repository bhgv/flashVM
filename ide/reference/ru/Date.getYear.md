# Date.getYear

[English](../en/Date.getYear.md)

Читает год в старом формате со смещением относительно 1900 в местном календаре хоста. Для полного года используйте getFullYear или getUTCFullYear.

## Синтаксис

```actionscript
getYear():Number
```

## Результат и поведение

Для недействительной даты результат равен NaN.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getYear());
```

## См. также

[Date](Date.md) · [Date.getUTCYear](Date.getUTCYear.md) · [Date.getFullYear](Date.getFullYear.md) · [Date.getUTCFullYear](Date.getUTCFullYear.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getYear%28%29)
