# Object

[English](../en/Object.md)

Создаёт динамическую запись с именованными полями. Общий прототип подходит для поведения, которое нужно нескольким записям.

## Синтаксис

```actionscript
Object()
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var item = new Object();
item.title = "Report";
trace(item.title); // Report
```

## См. также

[Object.hasOwnProperty](Object.hasOwnProperty.md) · [Object.isPrototypeOf](Object.isPrototypeOf.md) · [Object.addProperty](Object.addProperty.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_OBJECT_COERCION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html)
