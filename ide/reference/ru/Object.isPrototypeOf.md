# Object.isPrototypeOf

[English](../en/Object.isPrototypeOf.md)

Проверяет, входит ли текущий объект в цепочку прототипов другого объекта.

## Синтаксис

```actionscript
isPrototypeOf(theClass:Object):Boolean
```

## Параметры

- `theClass` — Объект, цепочка прототипов которого проверяется.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var item = new Object();
trace(Object.prototype.isPrototypeOf(item)); // true
```

## См. также

[Object](Object.md) · [Object.hasOwnProperty](Object.hasOwnProperty.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/OBJECT_PROPERTY_QUERIES.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#isPrototypeOf%28%29)
