# Cell.sample

[English](sample.md) · [Руководство](../STYX-NAMED-VALUES.ru.md) · [Объявление](../../module/styxnamed.m#L149) · [Реализация](../../limbo/styxnamed_cell_value.b#L23)

Прочитать текущую ревизию и полное значение открытой ячейки `cell`.

```limbo
Cell.sample: fn(cell: self ref Cell): (array of byte, array of byte);
```

Подключите `sys.m` и `styxnamed.m`, загрузите `styxnamed.dis` и вызовите
`init()`. Используйте `cell.sample()` на живой аренде. Первый результат —
непрозрачная ревизия из восьми байт, второй — полный кадр с тегом размером
до 65 536 байт. Оба среза удерживают выданный буфер. Сохраните ревизию
без изменений для `Cell.commit`. Кадр разбирает `Styxvalue.decode`.
Снимок согласован, даже если значение потом изменится.

Вызов ждёт ответа. Сбой I/O, неверный кадр или закрытая ячейка дают
исключение. Операции на одном `Cell` выполняются последовательно.
Другие аренды могут одновременно читать или писать.

Метод требует аренду корня. Для аренды пути используйте getvalue и setvalue. [Cell.at](at.ru.md)

```limbo
(revision, frame) := cell.sample(); # Прочитать оба результата из одного состояния.
value := values->decode(frame);    # Декодировать независимое значение.
```

[Cell.commit](commit.ru.md) · [Парный пример](../../../lib/styxrpc/tests/flashvm/named_members.b)
