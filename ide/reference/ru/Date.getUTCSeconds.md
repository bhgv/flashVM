# Date.getUTCSeconds

[English](../en/Date.getUTCSeconds.md)

Читает секунду минуты в UTC. Диапазон 0–59.

## Синтаксис

```actionscript
getUTCSeconds():Number
```

## Результат и поведение

Для недействительной даты результат равен NaN.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getUTCSeconds()); // 5
```

## См. также

[Date](Date.md) · [Date.getSeconds](Date.getSeconds.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getUTCSeconds%28%29)
