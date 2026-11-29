# Table.selectindex

[English](table_selectindex.md) · [Руководство](../STYX-NAMED-TABLE.ru.md) · [Объявление](../../module/styxnamed.m#L83) · [Реализация](../../limbo/styxnamed_table.b#L46)

```limbo
selectindex: fn(table: self ref Table, index: int): ref Table;
```

Добавить неотрицательный индекс `int` к заимствованному пути. Результат удерживает ту же аренду, без I/O. Отрицательный индекс или путь длиннее 32 ключей даёт исключение. Границы узла проверяются при чтении или записи.

Требуется загруженный модуль Styxnamed. Используйте хостовый компилятор Limbo для приведённого синтаксиса.

```limbo
entry := cell[2];
```
