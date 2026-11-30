# Styxnamed.unpack

[English](unpack.md) · [Руководство](../STYX-NAMED-VALUES.ru.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_carrier.b)

Подключите `sys.m` и `styxnamed.m`. Загрузите и инициализируйте Styxnamed.

```limbo
unpack(frame: array of byte): ref Message
```

Разбирает одну полную S-запись в Message и погашает жетон, если он присутствует. Получатель открывает собственные аренды. Присоединение ссылки может выполнять I/O и завершиться ошибкой для закрытой или чужой области. Закройте полученные ссылки после использования. Неверная запись и повторный приём жетона вызывают исключение.

Используйте [`unpackrecord`](unpackrecord.ru.md) для выдачи байтового тела или записи с неизвестным тегом. [`unpacklegacy`](unpacklegacy.ru.md) читает прежний формат.

```limbo
message := named->unpack(<-input); # Разбираем массив из типизированного канала.
```

[Парный пример](../../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
