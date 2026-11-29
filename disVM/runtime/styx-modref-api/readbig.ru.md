# Styxmodref.Cell.readbig

[English](readbig.md)

[Руководство](../STYX-MODULE-REFS.ru.md) · [Объявление](../../module/styxmodref.m#L26) · [Реализация](../../limbo/styxmodref.b#L158)

```limbo
readbig: fn(cell: self ref Cell): big;
```

Вернуть текущее значение `big` у владельца. Достаточно аренды только для чтения. Подключите `sys.m` и `styxmodref.m`,
загрузите [Styxmodref](init.ru.md). Передайте действующий `cell` вида
`Styxmodref->Big`, полученный через [adopt](adopt.ru.md) или
[типизированный захват](capturetyped.ru.md).
Использует все 64 знаковых бита, в том числе за пределами точного диапазона Number в AS.

Вызов может ждать владельца и заимствует Cell. Выполняйте операции одного
позиционного Cell последовательно. Закрытие, несоответствие типа, отзыв,
отказ, неверные данные или сбой связи вызывают исключение.

```limbo
current := cell.readbig();
cell.close(); # Освободить аренду после последнего обращения.
```

[Парный пример](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md) ·
[Cell.writebig](writebig.ru.md) · [Cell.close](close.ru.md)
