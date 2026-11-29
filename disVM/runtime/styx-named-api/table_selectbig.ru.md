# Table.selectbig

[English](table_selectbig.md) · [Руководство](../STYX-NAMED-TABLE.ru.md) · [Объявление](../../module/styxnamed.m#L87) · [Реализация](../../limbo/styxnamed_table.b#L53)

```limbo
selectbig: fn(table: self ref Table, index: big): ref Table;
```

Добавить числовой ключ `big` от 0 до 4 294 967 294. Результат удерживает ту же аренду без I/O. Неверный индекс или глубина свыше 32 дают исключение. У записи с ростом Array есть отдельный верхний предел индекса.

Требуется загруженный модуль Styxnamed. Используйте хостовый компилятор Limbo для приведённого синтаксиса.

```limbo
entry := cell[big 4294967294];
```
