# Date.getTime

[English](../en/Date.getTime.md)

Возвращает время в миллисекундах от эпохи UTC. Отрицательные значения соответствуют моментам до начала эпохи.

## Синтаксис

```actionscript
getTime():Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(5000);
trace(stamp.getTime()); // 5000
```

## См. также

[Date](Date.md) · [Date.valueOf](Date.valueOf.md) · [Date.setTime](Date.setTime.md) · [Date.UTC](Date.UTC.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getTime%28%29)
