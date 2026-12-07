# TableIterator

[English](../en/TableIterator.md)

Локальный курсор из [Table.iterator](Table.iterator.md). Удерживает снимок ключей и исходный Table. Храните и используйте его в контексте FlashVM, где он создан.

## Синтаксис

```actionscript
var cursor = table.iterator();
```

## Пример

```actionscript
var t = table { name: "lab" };
trace(t.iterator().next()[0]);
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[Table.iterator](Table.iterator.md) · [TableIterator.next](TableIterator.next.md) · [Реализация](../../../flashVM/src/standard/table_methods.cpp)
