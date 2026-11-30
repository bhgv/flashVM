# Styxnamed.unpack

[Русский](unpack.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_carrier.b)

Include `sys.m` and `styxnamed.m`. Load and initialize Styxnamed.

```limbo
unpack(frame: array of byte): ref Message
```

Decode one complete S-record into a Message and redeem any ticket. The receiver opens independent leases. Attaching a reference may perform I/O and fail for a closed or foreign scope. Close the returned references after use. Invalid data and replayed tickets raise an exception.

Use [`unpackrecord`](unpackrecord.md) to receive a byte body or an unknown schema as a complete record. [`unpacklegacy`](unpacklegacy.md) reads the earlier format.

```limbo
message := named->unpack(<-input); # Decode bytes from a typed channel.
```

[Paired example](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
