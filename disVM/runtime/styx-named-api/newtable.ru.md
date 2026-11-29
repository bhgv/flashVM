# Styxnamed.newtable

[English](newtable.md) · [Именованные значения](../STYX-NAMED-VALUES.ru.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_projection.b)

```limbo
newtable: fn(): ref Table;
```

Подключите `sys.m` и `styxnamed.m`. Загрузите и инициализируйте Styxnamed, затем импортируйте `Table`. Вызов без аргументов создаёт пустой редактируемый гибридный Table. Он владеет своим графом и не открывает именованную службу или канал.

Числовые ключи, строковые ключи и вложенные члены доступны через обычные селекторы. Присваивание Table из другого графа копирует выбранное поддерево. Присваивание внутри одного графа создаёт связь по идентичности. Такая связь может замкнуть цикл. [Table.value](table_value.ru.md) копирует выбранное поддерево для сообщения. [Table.close](table_close.ru.md) отключает селекторы той же группы. Выполняйте правки и закрытие последовательно. Неверный путь или слишком большой граф вызывает исключение до сохранения правки.

```limbo
Table, Message: import named;
table := named->newtable();
table[2] = 7;              # Числовой ключ.
table["2"] = "named";      # Отдельный строковый ключ.
table.next = table;       # Ссылка на тот же Table.
frame := named->pack(ref Message.Data(table.value()));
table.close();
```

[Рабочий типизированный вызов](../../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
