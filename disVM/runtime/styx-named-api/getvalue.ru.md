# Cell.getvalue

[English](getvalue.md) · [Руководство](../STYX-NAMED-VALUES.ru.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_cell_value.b)

```limbo
Cell.getvalue(): ref Styxvalue->Value
```

Читает ячейку через её открытый fid и возвращает текущее значение во владение вызывающему. Чтение может ждать ответа. Закрытая аренда, неверный ответ или сбой транспорта дают исключение. Операции на fid выполняются последовательно.

Аренда пути возвращает выбранный член как независимое значение. [Cell.at](at.ru.md)

```limbo
current := cell.getvalue();
```
