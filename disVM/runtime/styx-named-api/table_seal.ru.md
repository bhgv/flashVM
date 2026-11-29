# Styxnamed.Table.seal

[English](table_seal.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_table_access.b)

```limbo
seal: fn(table: self ref Table);
```

Защищает выбранный локальный гибридный Table от добавления, замены и удаления собственных слотов. Вызовите для корня или пути, чьё текущее значение — Table в локальном графе. Все ссылки на этот узел видят защиту. Для вложенного Table или Array действуют его собственные правила доступа.

Вызов ничего не возвращает и не обращается к Styx. Повторный вызов допустим. Общее или закрытое представление, отсутствующий путь и другой вид значения вызывают исключение и сохраняют прежний граф. Передача снимка сохраняет правила доступа.

```limbo
row := named->newtable();
row.count = 7;
row.seal();
```

[Table.lock](table_lock.ru.md) · [Table.delete](table_delete.ru.md) · [Парный пример](../../../lib/styxrpc/tests/flashvm/TABLE-ACCESS.ru.md)
