# Styxnamed.pack

[English](pack.md) · [Руководство](../STYX-NAMED-VALUES.ru.md) · [Объявление](../../module/styxnamed.m) · [Реализация](../../limbo/styxnamed_carrier.b)

Подключите `sys.m` и `styxnamed.m`. Загрузите и инициализируйте Styxnamed.

```limbo
pack(message: ref Message): array of byte
```

Кодирует инициализированный Message в полную S-запись. Для именованных ячеек возвращает запись с одноразовым жетоном, который удерживает аренды до приёма. Размер исходной полной записи ограничен 8192 байтами. Неверная форма или закрытая ссылка вызывает исключение. Если массив с жетоном не будет отправлен, вызовите [`dropcarrier(array)`](dropcarrier.ru.md).

Используйте [`packrecord`](packrecord.ru.md) с `RecordMessage.Bytes` или `RecordMessage.Framed` для байтового тела или готовой записи. [`packlegacy`](packlegacy.ru.md) выдаёт кадр предыдущего формата.

```limbo
output <-= named->pack(message); # Передаём собственный массив по типизированному каналу.
```

[Парный пример](../../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)
