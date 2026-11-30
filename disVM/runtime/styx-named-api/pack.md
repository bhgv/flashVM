# Styxnamed.pack

[Русский](pack.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed_carrier.b)

Include `sys.m` and `styxnamed.m`. Load and initialize Styxnamed.

```limbo
pack(message: ref Message): array of byte
```

Encode an initialized Message as a complete S-record. For named cells, the result contains a one-shot ticket that holds the leases until receipt. The original full record is limited to 8192 bytes. An invalid shape or closed reference raises an exception. Call [`dropcarrier(array)`](dropcarrier.md) to retire a ticket if its array will be discarded.

Use [`packrecord`](packrecord.md) with `RecordMessage.Bytes` or `RecordMessage.Framed` for a byte body or an existing record. [`packlegacy`](packlegacy.md) uses the earlier format.

```limbo
output <-= named->pack(message); # Send the owned bytes through a typed channel.
```

[Paired example](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
