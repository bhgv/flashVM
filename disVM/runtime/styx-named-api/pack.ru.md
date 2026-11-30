# Styxnamed.pack

[English](pack.md) · [Limbo](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_carrier.b)

```limbo
pack: fn(message: ref RecordMessage, mode: int): ref RecordMessage;
```

Передайте простой тип Limbo, `ref Table`, `RecordMessage`, полную
запись или тело. По умолчанию и с `RawRecords` результатом будет
`RecordMessage.Framed` с `SRecord`. `ByteRecords` даёт
`RecordMessage.Bytes` с `SRecordData`, его исходным тегом и CRC.
При необходимости представление открывает аренду именованных ячеек.
В обоих случаях результат можно передать обычным `send`. Неверный
флаг и недоступные именованные ячейки вызывают исключение.

```limbo
body := named->pack(big 9007199254740993, Styxnamed->ByteRecords);
channel.send(body);
```

[Styxnamed.unpack](unpack.ru.md)
