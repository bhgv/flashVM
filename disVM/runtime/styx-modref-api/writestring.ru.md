# Styxmodref.Cell.writestring

[English](writestring.md)

[Руководство](../STYX-MODULE-REFS.ru.md) · [Объявление](../../module/styxmodref.m#L32) · [Реализация](../../limbo/styxmodref.b#L199)

```limbo
writestring: fn(cell: self ref Cell, value: string);
```

Записать `value` в исходное значение `string`. Нужна аренда с правом записи. Успех подтверждает одну запись. Подключите `sys.m` и `styxmodref.m`,
загрузите [Styxmodref](init.ru.md). Передайте действующий `cell` вида
`Styxmodref->String`, полученный через [adopt](adopt.ru.md) или
[типизированный захват](capturetyped.ru.md).
Поддерживает nil и строки до 1024 байт UTF-8. Переданная длина должна совпасть с длиной полного текста.

Вызов может ждать владельца и заимствует Cell. Выполняйте операции одного
позиционного Cell последовательно. Закрытие, несоответствие типа, отзыв,
отказ, неверные данные или сбой связи вызывают исключение. Если подтверждение отправленной записи потеряно, значение могло измениться.

```limbo
cell.writestring("готово");
cell.close(); # Освободить аренду после последнего обращения.
```

[Парный пример](../../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md) ·
[Cell.readstring](readstring.ru.md) · [Cell.close](close.ru.md)
