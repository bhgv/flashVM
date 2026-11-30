# Styxnamed.packrecord

[Русский](packrecord.ru.md) · [Declaration](../../module/styxnamed.m) · [Carriers](../STYX-NAMED-VALUES.md) · [Implementation](../../limbo/styxnamed_carrier.b)

```limbo
packrecord(message: ref RecordMessage): array of byte
```

Load and initialize Styxnamed. Supply a non-nil message. `Typed` encodes the value, `Bytes` frames the body and `Framed` keeps the complete original record. The returned array holds the frame or a one-shot lease ticket if the record needs named cells. The record limit is 8192 bytes. A stale reference, invalid record or failed registry operation raises. Call [dropcarrier](dropcarrier.md) if the bytes will be discarded.
