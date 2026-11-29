# Styxmodref.Cell.readstring

[English](readstring.md)

[Руководство](../STYX-MODULE-REFS.ru.md) · [Объявление](../../module/styxmodref.m#L31) · [Реализация](../../limbo/styxmodref.b#L182)

```limbo
readstring: fn(cell: self ref Cell): string;
```

Вернуть текущее значение `string` у владельца. Достаточно аренды только для чтения. Подключите `sys.m` и `styxmodref.m`,
загрузите [Styxmodref](init.ru.md). Передайте действующий `cell` вида
`Styxmodref->String`, полученный через [adopt](adopt.ru.md) или
[типизированный захват](capturetyped.ru.md).
Поддерживает nil и строки до 1024 байт UTF-8. Переданная длина должна совпасть с длиной полного текста.

Вызов может ждать владельца и заимствует Cell. Выполняйте операции одного
позиционного Cell последовательно. Закрытие, несоответствие типа, отзыв,
отказ, неверные данные или сбой связи вызывают исключение.

```limbo
current := cell.readstring();
cell.close(); # Освободить аренду после последнего обращения.
```

[Парный пример](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md) ·
[Cell.writestring](writestring.ru.md) · [Cell.close](close.ru.md)
