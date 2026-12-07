# TableIterator.next

[English](../en/TableIterator.next.md)

Продвигает курсор и возвращает `[key, value]`. После последней записи возвращает `undefined`. Каждая пара представлена Array. Первая часть сохраняет тип ключа. Вторая содержит значение на момент вызова, чтение живого слота может ждать владельца.

## Синтаксис

```actionscript
next():Array
```

## Пример

```actionscript
var t = table { name: "lab" };
var rows = t.iterator();
var pair = rows.next();
while (pair) {
    trace(pair[0]);
    pair = rows.next();
}
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[TableIterator](TableIterator.md) · [Table.iterator](Table.iterator.md) · [Реализация](../../../flashVM/src/standard/table_methods.cpp)
