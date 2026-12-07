# Date.toString

[English](../en/Date.toString.md)

Форматирует выбранный момент как строку местного календаря. Для обмена данными независимо от локали используйте getTime или методы компонентов UTC.

## Синтаксис

```actionscript
toString():String
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.toString());
```

## См. также

[Date](Date.md) · [Date.getTimezoneOffset](Date.getTimezoneOffset.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#toString%28%29)
