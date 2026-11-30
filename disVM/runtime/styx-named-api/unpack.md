# Styxnamed.unpack

[Русский](unpack.ru.md) · [Limbo](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_carrier.b)

```limbo
unpack: fn(message: ref RecordMessage): ref RecordMessage;
```

Pass an `SRecord` or a tagged `SRecordData`. A complete frame may
also arrive as an `array of byte`. The compiler supplies the
corresponding `RecordMessage` variant. The function validates the
record, claims any carrier ticket and returns the same typed
projection as unflagged `recv`. A malformed frame raises an exception.

```limbo
value := named->unpack(channel.recv(Styxnamed->RawRecords));
```

[Styxnamed.pack](pack.md)
