# Object.toString

[English](../en/Object.toString.md)

Возвращает строковое представление для преобразования в текст. Обычный объект использует стандартное описание, пока не установлен свой метод.

## Синтаксис

```actionscript
toString():String
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var item = new Object();
item.count = 3;
item.toString = function() { return "Count " + this.count; };
trace(item.toString()); // Count 3
```

## См. также

[Object](Object.md) · [Object.valueOf](Object.valueOf.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_OBJECT_COERCION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#toString%28%29)
