# Object.valueOf

[English](../en/Object.valueOf.md)

Возвращает значение для числового или примитивного преобразования. Стандартная реализация обычного Object возвращает сам объект.

## Синтаксис

```actionscript
valueOf():Object
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var item = new Object();
item.count = 3;
item.valueOf = function() { return this.count; };
trace(Number(item)); // 3
```

## См. также

[Object](Object.md) · [Object.toString](Object.toString.md) · [Number](Number.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_OBJECT_COERCION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#valueOf%28%29)
