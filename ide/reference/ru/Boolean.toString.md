# Boolean.toString

[English](../en/Boolean.toString.md)

Возвращает строку true или false в нижнем регистре по сохранённому логическому значению.

## Синтаксис

```actionscript
toString():String
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var flag = new Boolean(true);
trace(flag.toString()); // true
```

## См. также

[Boolean](Boolean.md) · [Boolean.valueOf](Boolean.valueOf.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/BOOLEAN_LEGACY_CONVERSION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Boolean.html#toString%28%29)
