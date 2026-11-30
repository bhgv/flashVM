# Styxnamed.unpackrecord

[English](unpackrecord.md) · [Объявление](../../module/styxnamed.m) · [Каналы](../STYX-NAMED-VALUES.ru.md) · [Реализация](../../limbo/styxnamed_carrier.b)

```limbo
unpackrecord(wire: array of byte): ref RecordMessage
```

Загрузите и инициализируйте Styxnamed. Передайте один полный кадр до 8192 байтов. Функция погашает жетоны текущей пары и присоединяет самостоятельные ссылки до закрытия принимающего fid. Возвращает `Typed` для значения Styxnamed, `Bytes` для тега 12 и `Framed` для просмотра. Неверный формат, закрытые ссылки и повторное погашение вызывают исключение. Закройте полученные ссылки после использования.
