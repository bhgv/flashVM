# Table.selectname

[English](table_selectname.md) · [Руководство](../STYX-NAMED-TABLE.ru.md) · [Объявление](../../module/styxnamed.m#L79) · [Реализация](../../limbo/styxnamed_table.b#L39)

```limbo
selectname: fn(table: self ref Table, name: string): ref Table;
```

Добавить строковый `name` к заимствованному Table. Новый путь удерживает ту же аренду, без I/O. Для гибридной таблицы ключ остаётся строковым. Для обычных Array и Object каноническая десятичная строка выбирает индекс. Превышение глубины 32 даёт исключение.

Требуется загруженный модуль Styxnamed. Используйте хостовый компилятор Limbo для приведённого синтаксиса.

```limbo
items := cell["items"];
```
