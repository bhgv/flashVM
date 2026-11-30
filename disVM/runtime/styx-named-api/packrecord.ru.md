# Styxnamed.packrecord

[English](packrecord.md) · [Объявление](../../module/styxnamed.m) · [Каналы](../STYX-NAMED-VALUES.ru.md) · [Реализация](../../limbo/styxnamed_carrier.b)

```limbo
packrecord(message: ref RecordMessage): array of byte
```

Загрузите и инициализируйте Styxnamed. Передайте сообщение, отличное от nil. Вариант `Typed` кодирует значение, `Bytes` обрамляет тело, `Framed` сохраняет готовую запись. Выходной массив содержит кодированный кадр либо одноразовый жетон для именованных ячеек. Предел записи — 8192 байта. Закрытая ссылка, неверная запись и ошибки реестра вызывают исключение. Если массив будет отброшен, вызовите [dropcarrier](dropcarrier.ru.md).
