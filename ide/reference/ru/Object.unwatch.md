# Object.unwatch

[English](../en/Object.unwatch.md)

Снимает наблюдение за свойством. Последующие записи проходят без снятого обработчика.

## Синтаксис

```actionscript
unwatch(name:String):Boolean
```

## Параметры

- `name` — Имя свойства в объекте.

## Результат и поведение

Возвращает true, если найденный наблюдатель снят.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var item = new Object();
item.count = 3;
item.watch("count", function(name, oldValue, incoming) { return 1; });
trace(item.unwatch("count")); // true
item.count = 5;
trace(item.count); // 5
```

## См. также

[Object](Object.md) · [Object.watch](Object.watch.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/OBJECT_LEGACY_WATCH.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#unwatch%28%29)
