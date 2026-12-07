# Object.addProperty

[English](../en/Object.addProperty.md)

Создаёт свойство с обработчиками чтения и записи. Виртуальное поле может проверять значения и использовать общее состояние с другими полями.

## Синтаксис

```actionscript
addProperty(name:String, getter:Function, setter:Function):Boolean
```

## Параметры

- `name` — Имя свойства в объекте.
- `getter` — Функция чтения без аргументов, this указывает на объект.
- `setter` — Функция, получающая присвоенное значение. null оставляет свойство без обработчика записи.

## Результат и поведение

Возвращает true при установке свойства. При отказе прежний метод или свойство остаётся доступным.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var item = new Object();
item.count = 3;
var read = function() { return this.count * 2; };
var write = function(n) { this.count = n / 2; };
item.addProperty("doubleCount", read, write);
item.doubleCount = 12;
trace(item.count); // 6
```

## См. также

[Object](Object.md) · [Object.watch](Object.watch.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/OBJECT_ADD_PROPERTY_FLAGS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#addProperty%28%29)
