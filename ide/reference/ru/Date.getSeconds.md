# Date.getSeconds

[English](../en/Date.getSeconds.md)

Читает секунду минуты в местном календаре хоста. Диапазон 0–59.

## Синтаксис

```actionscript
getSeconds():Number
```

## Результат и поведение

Для недействительной даты результат равен NaN.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getSeconds());
```

## См. также

[Date](Date.md) · [Date.getUTCSeconds](Date.getUTCSeconds.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getSeconds%28%29)
