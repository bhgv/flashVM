# Table.keys

[English](../en/Table.keys.md)

Возвращает новый Array собственных числовых и строковых ключей. Числовые ключи идут первыми. Порядок внутри каждой группы не задан. Живой слот добавляет свой ключ без чтения. Предел составляет 65 536 ключей.

## Синтаксис

```actionscript
keys():Array
```

## Пример

```actionscript
var t = table { 3: nil, name: "lab" };
trace(t.keys().length);
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[Table](Table.md) · [Table.iterator](Table.iterator.md) · [Table.isKey](Table.isKey.md) · [Реализация](../../../flashVM/src/standard/table_methods.cpp)
