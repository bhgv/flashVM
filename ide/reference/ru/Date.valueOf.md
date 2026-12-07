# Date.valueOf

[English](../en/Date.valueOf.md)

Читает исходное время в том же формате Number, что getTime. Метод может использоваться числовым преобразованием.

## Синтаксис

```actionscript
valueOf():Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(1500);
trace(stamp.valueOf()); // 1500
```

## См. также

[Date](Date.md) · [Date.getTime](Date.getTime.md) · [Date.UTC](Date.UTC.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CONVERSION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#valueOf%28%29)
