# Object.isPropertyEnumerable

[English](../en/Object.isPropertyEnumerable.md)

Проверяет, участвует ли собственное свойство объекта в перечислении, например в for…in.

## Синтаксис

```actionscript
isPropertyEnumerable(name:String):Boolean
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
trace(item.isPropertyEnumerable("count")); // true
```

## См. также

[Object](Object.md) · [Object.hasOwnProperty](Object.hasOwnProperty.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/OBJECT_PROPERTY_QUERIES.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#isPropertyEnumerable%28%29)
