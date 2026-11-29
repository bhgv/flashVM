# Styxnamed.Table.lock

[English](table_lock.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_table_access.b)

```limbo
lock: fn(table: self ref Table);
```

Передайте представление существующего собственного ключа локального гибридного Table из [Styxnamed.newtable](newtable.ru.md). Операция делает слот постоянным, в том числе когда его текущее значение равно nil. Чтобы задать такое значение в универсальном слоте, вызовите `putvalue(ref Value.Nullval(0))` с импортом `Value` из Styxvalue. Числовой ключ и совпадающая по написанию строка независимы. Повторный вызов допустим.

Вызов ничего не возвращает и не обращается к Styx. Отсутствующий слот, закрытое или общее представление и другой вид контейнера вызывают исключение. При ошибке прежний граф сохраняется. При передаче снимка защита сохраняется.

```limbo
row := named->newtable();
row.label = "Начальное значение";
row.label.lock();
```

[Table.seal](table_seal.ru.md) · [Table.delete](table_delete.ru.md) · [Парный пример](../../../lib/styxrpc/tests/flashvm/TABLE-ACCESS.ru.md)
