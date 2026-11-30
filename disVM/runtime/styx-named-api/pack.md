# Styxnamed.pack

[Русский](pack.ru.md) · [Limbo](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_carrier.b)

```limbo
pack: fn(message: ref RecordMessage, mode: int): ref RecordMessage;
```

Pass a Limbo scalar, a `ref Table`, a boxed `RecordMessage`, a full
record or a body. The default and `RawRecords` return
`RecordMessage.Framed` with an `SRecord`. `ByteRecords` returns
`RecordMessage.Bytes` with an `SRecordData`, source tag and CRC.
The view obtains a lease for named cells when necessary. Either
result can be sent with ordinary `send`. Invalid flags and
unavailable cells raise an exception.

```limbo
body := named->pack(big 9007199254740993, Styxnamed->ByteRecords);
channel.send(body);
```

[Styxnamed.unpack](unpack.md)
