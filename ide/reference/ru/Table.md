# Table

[English](../en/Table.md)

Гибридная таблица с отдельными числовыми и строковыми ключами. `new Table()` создаёт пустую таблицу. У литералов Table те же методы. Строковый ключ `"2"` независим от числового `2`. Значения могут содержать вложенные таблицы и живые привязки.

## Синтаксис

```actionscript
new Table():Table
```

## Пример

```actionscript
var t = new Table();
t[2] = "north";
t["2"] = "label";
trace(t.isKey(2));
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[Table.isKey](Table.isKey.md) · [Table.keys](Table.keys.md) · [Table.slice](Table.slice.md) · [Table.iterator](Table.iterator.md) · [Реализация](../../../flashVM/src/standard/table_methods.cpp)
