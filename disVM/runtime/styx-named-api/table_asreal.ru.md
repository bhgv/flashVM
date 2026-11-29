# Table.asreal

[English](table_asreal.md) · [Руководство](../STYX-NAMED-TABLE.ru.md) · [Объявление](../../module/styxnamed.m#L103) · [Реализация](../../limbo/styxnamed_table.b#L168)

```limbo
asreal: fn(table: self ref Table): real;
```

Прочитать текущее число binary64 как `real`. Остальные виды дают исключение. Используйте явное приведение `real` или присваивание в `real`.

Требуется загруженный модуль Styxnamed. Используйте хостовый компилятор Limbo для приведённого синтаксиса.

Чтение может ждать ответа. Ошибка пути, закрытая аренда или сбой I/O дают исключение. Сериализуйте операции на общем fid.

```limbo
n := real entry;
```
