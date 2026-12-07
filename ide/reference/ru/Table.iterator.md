# Table.iterator

[English](../en/Table.iterator.md)

Создаёт локальный [TableIterator](TableIterator.md) по текущему множеству ключей. При каждом `next()` читается текущее значение очередного ключа, удалённые записи пропускаются. Ключи, добавленные позже, остаются за пределами снимка. Итератор удерживает Table и может ждать чтения живого слота.

## Синтаксис

```actionscript
iterator():TableIterator
```

## Пример

```actionscript
var t = table { name: "lab" };
var rows = t.iterator();
var pair = rows.next();
trace(pair[1]);
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[Table](Table.md) · [TableIterator.next](TableIterator.next.md) · [Table.keys](Table.keys.md) · [Реализация](../../../flashVM/src/standard/table_methods.cpp)
