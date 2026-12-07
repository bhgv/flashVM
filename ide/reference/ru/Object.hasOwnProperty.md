# Object.hasOwnProperty

[English](../en/Object.hasOwnProperty.md)

Проверяет наличие свойства у самого объекта. Свойства прототипа не участвуют в проверке.

## Синтаксис

```actionscript
hasOwnProperty(name:String):Boolean
```

## Параметры

- `name` — Имя свойства в объекте.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var item = new Object();
item.count = 3;
trace(item.hasOwnProperty("count")); // true
trace(item.hasOwnProperty("toString")); // false
```

## См. также

[Object](Object.md) · [Object.isPropertyEnumerable](Object.isPropertyEnumerable.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/OBJECT_PROPERTY_QUERIES.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#hasOwnProperty%28%29)
