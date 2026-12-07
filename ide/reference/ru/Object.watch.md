# Object.watch

[English](../en/Object.watch.md)

Перехватывает запись в именованное свойство. Обработчик видит прежнее и предложенное значения и возвращает значение для сохранения.

## Синтаксис

```actionscript
watch(name:String, callback:Function, [userData:Object]):Boolean
```

## Параметры

- `name` — Имя свойства в объекте.
- `callback` — Получает (имя, старое значение, новое значение, пользовательские данные). Верните значение для сохранения.
- `userData` — Необязательное значение, передаваемое каждому вызову.

## Результат и поведение

Возвращает признак установки наблюдателя. Объект удерживает обработчик до удаления. Старое сохранённое значение может отличаться от результата обработчика чтения.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var item = new Object();
item.count = 3;
var cap = function(name, oldValue, incoming, limit) { return Math.min(incoming, limit); };
item.watch("count", cap, 10);
item.count = 25;
trace(item.count); // 10
item.unwatch("count");
```

## См. также

[Object](Object.md) · [Object.unwatch](Object.unwatch.md) · [Object.addProperty](Object.addProperty.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/OBJECT_LEGACY_WATCH.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Object.html#watch%28%29)
