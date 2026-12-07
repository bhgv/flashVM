# Table.slice

[English](../en/Table.slice.md)

Копирует существующие числовые записи полуоткрытого интервала `[first, end)`. Обе границы — целые от 0 до 4 294 967 295. Если `first` пропущен, берётся 0. Если `end` пропущен, допустимы все числовые ключи. Исходные индексы и пропуски сохраняются. Копия поверхностная. Чтение живого слота может дождаться владельца.

## Синтаксис

```actionscript
slice([first:Number=0], [end:Number]):Table
```

## Пример

```actionscript
var t = table { 2: "second", 7: "seventh" };
var sample = t.slice(1, 5);
trace(sample[2]);
```

Расширение FlashVM для AS1/AS2. DisVM необязательна.

[Table](Table.md) · [Table.isKey](Table.isKey.md) · [Table.keys](Table.keys.md) · [Реализация](../../../flashVM/src/standard/table_methods.cpp)
