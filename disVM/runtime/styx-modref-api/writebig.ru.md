# Styxmodref.Cell.writebig

[English](writebig.md)

[Руководство](../STYX-MODULE-REFS.ru.md) · [Объявление](../../module/styxmodref.m#L27) · [Реализация](../../limbo/styxmodref.b#L170)

```limbo
writebig: fn(cell: self ref Cell, value: big);
```

Записать `value` в исходное значение `big`. Нужна аренда с правом записи. Успех подтверждает одну запись. Подключите `sys.m` и `styxmodref.m`,
загрузите [Styxmodref](init.ru.md). Передайте действующий `cell` вида
`Styxmodref->Big`, полученный через [adopt](adopt.ru.md) или
[типизированный захват](capturetyped.ru.md).
Использует все 64 знаковых бита, в том числе за пределами точного диапазона Number в AS.

Вызов может ждать владельца и заимствует Cell. Выполняйте операции одного
позиционного Cell последовательно. Закрытие, несоответствие типа, отзыв,
отказ, неверные данные или сбой связи вызывают исключение. Если подтверждение отправленной записи потеряно, значение могло измениться.

```limbo
cell.writebig(big 9007199254740993);
cell.close(); # Освободить аренду после последнего обращения.
```

[Парный пример](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md) ·
[Cell.readbig](readbig.ru.md) · [Cell.close](close.ru.md)
